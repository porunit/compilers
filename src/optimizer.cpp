#include "optimizer.hpp"

#include "value.hpp"

namespace mylang {

namespace {

LiteralExpr* asLiteral(const ExprPtr& e) {
  return dynamic_cast<LiteralExpr*>(e.get());
}

ExprPtr makeLiteral(const Value& v, SrcLoc loc) {
  auto lit = std::make_unique<LiteralExpr>(valueToLiteral(v));
  lit->loc = loc;
  return lit;
}
}

void Optimizer::optimize(Program& program) { optBlock(program); }

ExprPtr Optimizer::optExpr(ExprPtr e) {
  if (!e) return e;
  exprRepl_ = nullptr;
  e->accept(*this);
  return exprRepl_ ? std::move(exprRepl_) : std::move(e);
}

StmtPtr Optimizer::optStmt(StmtPtr s) {
  if (!s) return s;
  stmtRepl_ = nullptr;
  drop_ = false;
  s->accept(*this);
  if (drop_) return nullptr;
  return stmtRepl_ ? std::move(stmtRepl_) : std::move(s);
}

void Optimizer::optBlock(std::vector<StmtPtr>& stmts) {
  std::vector<StmtPtr> out;
  for (auto& st : stmts) {
    StmtPtr o = optStmt(std::move(st));
    if (!o) continue;
    const bool isReturn = dynamic_cast<ReturnStmt*>(o.get()) != nullptr;
    out.push_back(std::move(o));
    if (isReturn) break;
  }
  stmts = std::move(out);
}

void Optimizer::visit(LiteralExpr&) {}
void Optimizer::visit(VariableExpr&) {}

void Optimizer::visit(AssignExpr& e) { e.value = optExpr(std::move(e.value)); }

void Optimizer::visit(UnaryExpr& e) {
  e.operand = optExpr(std::move(e.operand));
  if (LiteralExpr* o = asLiteral(e.operand)) {
    try {
      Value res = applyUnary(e.op, literalToValue(o->value), e.loc);
      exprRepl_ = makeLiteral(res, e.loc);
    } catch (const RuntimeError&) {

    }
  }
}

void Optimizer::visit(BinaryExpr& e) {
  e.left = optExpr(std::move(e.left));
  e.right = optExpr(std::move(e.right));
  LiteralExpr* l = asLiteral(e.left);
  LiteralExpr* r = asLiteral(e.right);
  if (l && r) {
    try {
      Value res = applyBinary(e.op, literalToValue(l->value), literalToValue(r->value), e.loc);
      exprRepl_ = makeLiteral(res, e.loc);
    } catch (const RuntimeError&) {

    }
  }
}

void Optimizer::visit(LogicalExpr& e) {
  e.left = optExpr(std::move(e.left));
  e.right = optExpr(std::move(e.right));

  if (LiteralExpr* l = asLiteral(e.left)) {
    bool lt = isTruthy(literalToValue(l->value));
    if (e.op == Op::Or) {
      exprRepl_ = lt ? std::move(e.left) : std::move(e.right);
    } else {
      exprRepl_ = lt ? std::move(e.right) : std::move(e.left);
    }
  }
}

void Optimizer::visit(CallExpr& e) {
  e.callee = optExpr(std::move(e.callee));
  for (auto& a : e.args) a = optExpr(std::move(a));
}

void Optimizer::visit(ArrayExpr& e) {
  for (auto& el : e.elements) el = optExpr(std::move(el));
}

void Optimizer::visit(IndexExpr& e) {
  e.object = optExpr(std::move(e.object));
  e.index = optExpr(std::move(e.index));
}

void Optimizer::visit(IndexAssignExpr& e) {
  e.object = optExpr(std::move(e.object));
  e.index = optExpr(std::move(e.index));
  e.value = optExpr(std::move(e.value));
}

void Optimizer::visit(VarDeclStmt& s) {
  if (s.init) s.init = optExpr(std::move(s.init));
}

void Optimizer::visit(FunDeclStmt& s) { optBlock(s.body); }

void Optimizer::visit(ExprStmt& s) { s.expr = optExpr(std::move(s.expr)); }

void Optimizer::visit(PrintStmt& s) { s.expr = optExpr(std::move(s.expr)); }

void Optimizer::visit(BlockStmt& s) { optBlock(s.statements); }

void Optimizer::visit(IfStmt& s) {
  s.cond = optExpr(std::move(s.cond));
  s.thenBranch = optStmt(std::move(s.thenBranch));
  if (s.elseBranch) s.elseBranch = optStmt(std::move(s.elseBranch));

  if (LiteralExpr* c = asLiteral(s.cond)) {
    if (isTruthy(literalToValue(c->value))) {
      if (s.thenBranch) stmtRepl_ = std::move(s.thenBranch);
      else drop_ = true;
    } else {
      if (s.elseBranch) stmtRepl_ = std::move(s.elseBranch);
      else drop_ = true;
    }
  }
}

void Optimizer::visit(WhileStmt& s) {
  s.cond = optExpr(std::move(s.cond));
  s.body = optStmt(std::move(s.body));

  if (LiteralExpr* c = asLiteral(s.cond)) {
    if (!isTruthy(literalToValue(c->value))) drop_ = true;
  }
}

void Optimizer::visit(ReturnStmt& s) {
  if (s.value) s.value = optExpr(std::move(s.value));
}

}
