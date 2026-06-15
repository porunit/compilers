#pragma once

#include <string>
#include <vector>

#include "ast.hpp"
#include "environment.hpp"
#include "value.hpp"

namespace mylang {

class Interpreter : public ExprVisitor, public StmtVisitor {
 public:
  explicit Interpreter(std::string filename);

  int run(Program& program);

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
  Value evaluate(Expr& e);
  void execute(Stmt& s);
  void executeBlock(std::vector<StmtPtr>& statements, Environment* blockEnv);

  Value callFunction(const std::shared_ptr<Function>& fn, std::vector<Value> args, SrcLoc loc);
  std::string where(SrcLoc loc) const;

  std::string filename_;
  Environment globals_;
  Environment* env_;
  Value result_;
  int callDepth_ = 0;
};

}
