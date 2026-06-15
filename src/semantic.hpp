#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"

namespace mylang {

class SemanticAnalyzer : public ExprVisitor, public StmtVisitor {
 public:
  explicit SemanticAnalyzer(std::string filename) : filename_(std::move(filename)) {}

  bool analyze(Program& program);

  bool hadError() const { return hadError_; }
  bool hadWarning() const { return hadWarning_; }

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

  enum class CType { Unknown, Number, String, Bool, Nil };

  struct Symbol {
    enum class Kind { Var, Fun, Param };
    Kind kind;
    SrcLoc declaredAt;
    bool used = false;
  };
  using Scope = std::unordered_map<std::string, Symbol>;

  void beginScope();
  void endScope();
  void declare(const std::string& name, Symbol::Kind kind, SrcLoc loc);
  Symbol* resolve(const std::string& name);

  CType evalExpr(Expr& e);
  void exec(Stmt& s) { s.accept(*this); }

  void analyzeStmtList(std::vector<StmtPtr>& stmts);

  void error(SrcLoc loc, const std::string& msg);
  void warn(SrcLoc loc, const std::string& msg);
  std::string where(SrcLoc loc) const;

  std::string filename_;
  std::vector<Scope> scopes_;
  CType curType_ = CType::Unknown;
  bool hadError_ = false;
  bool hadWarning_ = false;
};

}
