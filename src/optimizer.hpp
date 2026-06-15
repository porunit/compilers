#pragma once

#include <vector>

#include "ast.hpp"

namespace mylang {

class Optimizer : public ExprVisitor, public StmtVisitor {
 public:
  void optimize(Program& program);

  void visit(LiteralExpr&) override;
  void visit(VariableExpr&) override;
  void visit(AssignExpr&) override;
  void visit(UnaryExpr&) override;
  void visit(BinaryExpr&) override;
  void visit(LogicalExpr&) override;
  void visit(CallExpr&) override;
  void visit(ArrayExpr&) override;
  void visit(IndexExpr&) override;
  void visit(IndexAssignExpr&) override;

  void visit(VarDeclStmt&) override;
  void visit(FunDeclStmt&) override;
  void visit(ExprStmt&) override;
  void visit(PrintStmt&) override;
  void visit(BlockStmt&) override;
  void visit(IfStmt&) override;
  void visit(WhileStmt&) override;
  void visit(ReturnStmt&) override;

 private:
  ExprPtr optExpr(ExprPtr e);
  StmtPtr optStmt(StmtPtr s);
  void optBlock(std::vector<StmtPtr>& stmts);

  ExprPtr exprRepl_;
  StmtPtr stmtRepl_;
  bool drop_ = false;
};

}
