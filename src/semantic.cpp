#include "semantic.hpp"

#include <algorithm>
#include <utility>

#include "errors.hpp"

namespace mylang {

bool SemanticAnalyzer::analyze(Program& program) {
  hadError_ = false;
  hadWarning_ = false;
  beginScope();

  declare("len", Symbol::Kind::Fun, SrcLoc{0, 0});
  resolve("len")->used = true;
  analyzeStmtList(program);
  endScope();
  return !hadError_;
}

void SemanticAnalyzer::analyzeStmtList(std::vector<StmtPtr>& stmts) {

  for (auto& s : stmts)
    if (auto* fn = dynamic_cast<FunDeclStmt*>(s.get()))
      declare(fn->name, Symbol::Kind::Fun, fn->loc);
  for (auto& s : stmts) exec(*s);
}

void SemanticAnalyzer::beginScope() { scopes_.emplace_back(); }

void SemanticAnalyzer::endScope() {
  Scope& scope = scopes_.back();

  std::vector<std::pair<std::string, Symbol>> unused;
  for (const auto& kv : scope) {
    if (!kv.second.used && kv.second.kind != Symbol::Kind::Param) {
      unused.push_back(kv);
    }
  }
  std::sort(unused.begin(), unused.end(), [](const auto& a, const auto& b) {
    if (a.second.declaredAt.line != b.second.declaredAt.line)
      return a.second.declaredAt.line < b.second.declaredAt.line;
    return a.second.declaredAt.column < b.second.declaredAt.column;
  });
  for (const auto& [name, sym] : unused) {
    const char* kind = sym.kind == Symbol::Kind::Fun ? "function" : "variable";
    warn(sym.declaredAt, std::string("unused ") + kind + " '" + name + "'");
  }

  scopes_.pop_back();
}

void SemanticAnalyzer::declare(const std::string& name, Symbol::Kind kind, SrcLoc loc) {
  scopes_.back().insert_or_assign(name, Symbol{kind, loc, false});
}

SemanticAnalyzer::Symbol* SemanticAnalyzer::resolve(const std::string& name) {
  for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
    auto found = it->find(name);
    if (found != it->end()) return &found->second;
  }
  return nullptr;
}

SemanticAnalyzer::CType SemanticAnalyzer::evalExpr(Expr& e) {
  e.accept(*this);
  return curType_;
}

void SemanticAnalyzer::visit(LiteralExpr& e) {
  if (std::holds_alternative<std::nullptr_t>(e.value)) curType_ = CType::Nil;
  else if (std::holds_alternative<bool>(e.value)) curType_ = CType::Bool;
  else if (std::holds_alternative<double>(e.value)) curType_ = CType::Number;
  else curType_ = CType::String;
}

void SemanticAnalyzer::visit(VariableExpr& e) {
  Symbol* s = resolve(e.name);
  if (!s) error(e.loc, "undeclared variable '" + e.name + "'");
  else s->used = true;
  curType_ = CType::Unknown;
}

void SemanticAnalyzer::visit(AssignExpr& e) {

  Symbol* s = resolve(e.name);
  if (!s) error(e.loc, "undeclared variable '" + e.name + "'");
  curType_ = evalExpr(*e.value);
}

void SemanticAnalyzer::visit(UnaryExpr& e) {
  CType t = evalExpr(*e.operand);
  if (e.op == Op::Neg) {
    if (t != CType::Unknown && t != CType::Number) {
      error(e.loc, "operand of unary '-' must be a number");
      curType_ = CType::Unknown;
    } else {
      curType_ = (t == CType::Number) ? CType::Number : CType::Unknown;
    }
  } else {
    curType_ = CType::Bool;
  }
}

void SemanticAnalyzer::visit(BinaryExpr& e) {
  CType l = evalExpr(*e.left);
  CType r = evalExpr(*e.right);
  const bool both = (l != CType::Unknown) && (r != CType::Unknown);

  switch (e.op) {
    case Op::Add:
      if (both) {
        if (l == CType::Number && r == CType::Number) curType_ = CType::Number;
        else if (l == CType::String && r == CType::String) curType_ = CType::String;
        else {
          error(e.loc, "operands of '+' must be both numbers or both strings");
          curType_ = CType::Unknown;
        }
      } else curType_ = CType::Unknown;
      break;
    case Op::Sub: case Op::Mul: case Op::Div: case Op::Mod:
      if (both) {
        if (l == CType::Number && r == CType::Number) curType_ = CType::Number;
        else {
          error(e.loc, std::string("operands of '") + opSymbol(e.op) + "' must be numbers");
          curType_ = CType::Unknown;
        }
      } else curType_ = CType::Unknown;
      break;
    case Op::Lt: case Op::Le: case Op::Gt: case Op::Ge:
      if (both) {
        if (l == CType::Number && r == CType::Number) curType_ = CType::Bool;
        else {
          error(e.loc, std::string("operands of '") + opSymbol(e.op) + "' must be numbers");
          curType_ = CType::Unknown;
        }
      } else curType_ = CType::Unknown;
      break;
    case Op::Eq: case Op::Ne:
      curType_ = CType::Bool;
      break;
    default:
      curType_ = CType::Unknown;
  }
}

void SemanticAnalyzer::visit(LogicalExpr& e) {
  evalExpr(*e.left);
  evalExpr(*e.right);
  curType_ = CType::Unknown;
}

void SemanticAnalyzer::visit(CallExpr& e) {
  evalExpr(*e.callee);
  for (auto& a : e.args) evalExpr(*a);
  curType_ = CType::Unknown;
}

void SemanticAnalyzer::visit(ArrayExpr& e) {
  for (auto& el : e.elements) evalExpr(*el);
  curType_ = CType::Unknown;
}

void SemanticAnalyzer::visit(IndexExpr& e) {
  CType obj = evalExpr(*e.object);
  evalExpr(*e.index);

  if (obj != CType::Unknown)
    error(e.loc, "cannot index a non-array value");
  curType_ = CType::Unknown;
}

void SemanticAnalyzer::visit(IndexAssignExpr& e) {
  CType obj = evalExpr(*e.object);
  evalExpr(*e.index);
  curType_ = evalExpr(*e.value);
  if (obj != CType::Unknown)
    error(e.loc, "cannot index a non-array value");
}

void SemanticAnalyzer::visit(VarDeclStmt& s) {

  if (s.init) evalExpr(*s.init);
  declare(s.name, Symbol::Kind::Var, s.loc);
}

void SemanticAnalyzer::visit(FunDeclStmt& s) {

  beginScope();
  for (const auto& p : s.params) declare(p, Symbol::Kind::Param, s.loc);
  analyzeStmtList(s.body);
  endScope();
}

void SemanticAnalyzer::visit(ExprStmt& s) { evalExpr(*s.expr); }
void SemanticAnalyzer::visit(PrintStmt& s) { evalExpr(*s.expr); }

void SemanticAnalyzer::visit(BlockStmt& s) {
  beginScope();
  analyzeStmtList(s.statements);
  endScope();
}

void SemanticAnalyzer::visit(IfStmt& s) {
  evalExpr(*s.cond);
  exec(*s.thenBranch);
  if (s.elseBranch) exec(*s.elseBranch);
}

void SemanticAnalyzer::visit(WhileStmt& s) {
  evalExpr(*s.cond);
  exec(*s.body);
}

void SemanticAnalyzer::visit(ReturnStmt& s) {
  if (s.value) evalExpr(*s.value);
}

std::string SemanticAnalyzer::where(SrcLoc loc) const {
  return filename_ + ":" + std::to_string(loc.line) + "." + std::to_string(loc.column);
}

void SemanticAnalyzer::error(SrcLoc loc, const std::string& msg) {
  hadError_ = true;
  report(Severity::Error, where(loc), msg);
}

void SemanticAnalyzer::warn(SrcLoc loc, const std::string& msg) {
  hadWarning_ = true;
  report(Severity::Warning, where(loc), msg);
}

}
