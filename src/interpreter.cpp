#include "interpreter.hpp"

#include <iostream>

#include "errors.hpp"

namespace mylang {

namespace {

struct ReturnException {
  Value value;
};

constexpr int kMaxCallDepth = 1000;

size_t checkIndex(const Value& idx, size_t size, SrcLoc loc) {
  if (!std::holds_alternative<double>(idx))
    throw RuntimeError{loc, std::string("array index must be a number, got ") + typeName(idx)};
  double d = std::get<double>(idx);
  if (d < 0 || d != static_cast<double>(static_cast<long long>(d)))
    throw RuntimeError{loc, "array index must be a non-negative integer"};
  size_t i = static_cast<size_t>(d);
  if (i >= size) throw RuntimeError{loc, "array index out of bounds"};
  return i;
}

Value builtinLen(const Value& v, SrcLoc loc) {
  if (std::holds_alternative<std::shared_ptr<ArrayObj>>(v))
    return Value(static_cast<double>(std::get<std::shared_ptr<ArrayObj>>(v)->elements.size()));
  if (std::holds_alternative<std::string>(v))
    return Value(static_cast<double>(std::get<std::string>(v).size()));
  throw RuntimeError{loc, "len() expects an array or string"};
}
}

Interpreter::Interpreter(std::string filename)
    : filename_(std::move(filename)), globals_(), env_(&globals_) {}

int Interpreter::run(Program& program) {
  try {
    for (auto& s : program) execute(*s);
  } catch (const RuntimeError& e) {
    report(Severity::Error, where(e.loc), e.message);
    return 70;
  } catch (const ReturnException&) {

    report(Severity::Error, filename_, "'return' outside of a function");
    return 70;
  }
  return 0;
}

Value Interpreter::evaluate(Expr& e) {
  e.accept(*this);
  return result_;
}

void Interpreter::execute(Stmt& s) { s.accept(*this); }

void Interpreter::executeBlock(std::vector<StmtPtr>& statements, Environment* blockEnv) {

  struct Restore {
    Environment*& slot;
    Environment* prev;
    ~Restore() { slot = prev; }
  } restore{env_, env_};

  env_ = blockEnv;
  for (auto& st : statements) execute(*st);
}

void Interpreter::visit(LiteralExpr& e) { result_ = literalToValue(e.value); }

void Interpreter::visit(VariableExpr& e) { result_ = env_->get(e.name, e.loc); }

void Interpreter::visit(AssignExpr& e) {
  Value v = evaluate(*e.value);
  env_->assign(e.name, v, e.loc);
  result_ = v;
}

void Interpreter::visit(UnaryExpr& e) {
  Value operand = evaluate(*e.operand);
  result_ = applyUnary(e.op, operand, e.loc);
}

void Interpreter::visit(BinaryExpr& e) {
  Value l = evaluate(*e.left);
  Value r = evaluate(*e.right);
  result_ = applyBinary(e.op, l, r, e.loc);
}

void Interpreter::visit(LogicalExpr& e) {

  Value l = evaluate(*e.left);
  if (e.op == Op::Or) {
    result_ = isTruthy(l) ? l : evaluate(*e.right);
  } else {
    result_ = !isTruthy(l) ? l : evaluate(*e.right);
  }
}

void Interpreter::visit(CallExpr& e) {

  if (auto* var = dynamic_cast<VariableExpr*>(e.callee.get())) {
    if (var->name == "len" && !env_->isDefined("len")) {
      if (e.args.size() != 1)
        throw RuntimeError{e.loc, "len() expects 1 argument(s) but got " +
                                      std::to_string(e.args.size())};
      result_ = builtinLen(evaluate(*e.args[0]), e.loc);
      return;
    }
  }

  Value callee = evaluate(*e.callee);
  std::vector<Value> args;
  args.reserve(e.args.size());
  for (auto& a : e.args) args.push_back(evaluate(*a));

  if (!std::holds_alternative<std::shared_ptr<Function>>(callee))
    throw RuntimeError{e.loc, std::string("can only call functions, got ") + typeName(callee)};

  result_ = callFunction(std::get<std::shared_ptr<Function>>(callee), std::move(args), e.loc);
}

void Interpreter::visit(ArrayExpr& e) {
  auto arr = std::make_shared<ArrayObj>();
  arr->elements.reserve(e.elements.size());
  for (auto& el : e.elements) arr->elements.push_back(evaluate(*el));
  result_ = Value(std::move(arr));
}

void Interpreter::visit(IndexExpr& e) {
  Value obj = evaluate(*e.object);
  if (!std::holds_alternative<std::shared_ptr<ArrayObj>>(obj))
    throw RuntimeError{e.loc, std::string("can only index arrays, got ") + typeName(obj)};
  Value idx = evaluate(*e.index);
  auto& elems = std::get<std::shared_ptr<ArrayObj>>(obj)->elements;
  result_ = elems[checkIndex(idx, elems.size(), e.loc)];
}

void Interpreter::visit(IndexAssignExpr& e) {
  Value obj = evaluate(*e.object);
  if (!std::holds_alternative<std::shared_ptr<ArrayObj>>(obj))
    throw RuntimeError{e.loc, std::string("can only index arrays, got ") + typeName(obj)};
  Value idx = evaluate(*e.index);
  Value val = evaluate(*e.value);
  auto& elems = std::get<std::shared_ptr<ArrayObj>>(obj)->elements;
  elems[checkIndex(idx, elems.size(), e.loc)] = val;
  result_ = val;
}

Value Interpreter::callFunction(const std::shared_ptr<Function>& fn,
                                std::vector<Value> args, SrcLoc loc) {
  FunDeclStmt* decl = fn->decl;
  if (args.size() != decl->params.size()) {
    throw RuntimeError{loc, "expected " + std::to_string(decl->params.size()) +
                                " argument(s) but got " + std::to_string(args.size())};
  }
  if (callDepth_ >= kMaxCallDepth) throw RuntimeError{loc, "recursion too deep"};

  ++callDepth_;
  struct DepthGuard {
    int& d;
    ~DepthGuard() { --d; }
  } depthGuard{callDepth_};

  Environment callEnv(&globals_);
  for (size_t i = 0; i < decl->params.size(); ++i)
    callEnv.define(decl->params[i], std::move(args[i]));

  try {
    executeBlock(decl->body, &callEnv);
  } catch (ReturnException& r) {
    return std::move(r.value);
  }
  return Value(nullptr);
}

void Interpreter::visit(VarDeclStmt& s) {
  Value v = s.init ? evaluate(*s.init) : Value(nullptr);
  env_->define(s.name, std::move(v));
}

void Interpreter::visit(FunDeclStmt& s) {
  env_->define(s.name, Value(std::make_shared<Function>(Function{&s})));
}

void Interpreter::visit(ExprStmt& s) { evaluate(*s.expr); }

void Interpreter::visit(PrintStmt& s) {
  Value v = evaluate(*s.expr);
  std::cout << toDisplayString(v) << "\n";
}

void Interpreter::visit(BlockStmt& s) {
  Environment blockEnv(env_);
  executeBlock(s.statements, &blockEnv);
}

void Interpreter::visit(IfStmt& s) {
  if (isTruthy(evaluate(*s.cond))) {
    execute(*s.thenBranch);
  } else if (s.elseBranch) {
    execute(*s.elseBranch);
  }
}

void Interpreter::visit(WhileStmt& s) {
  while (isTruthy(evaluate(*s.cond))) {
    execute(*s.body);
  }
}

void Interpreter::visit(ReturnStmt& s) {
  Value v = s.value ? evaluate(*s.value) : Value(nullptr);
  throw ReturnException{std::move(v)};
}

std::string Interpreter::where(SrcLoc loc) const {
  return filename_ + ":" + std::to_string(loc.line) + "." + std::to_string(loc.column);
}

}
