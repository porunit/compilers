#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <variant>
#include <vector>

namespace mylang {

struct SrcLoc {
  int line = 0;
  int column = 0;
};

using LiteralValue = std::variant<std::nullptr_t, double, bool, std::string>;

enum class Op {
  Add, Sub, Mul, Div, Mod,
  Eq, Ne, Lt, Le, Gt, Ge,
  And, Or,
  Neg, Not
};
const char* opSymbol(Op op);

struct LiteralExpr;
struct VariableExpr;
struct AssignExpr;
struct UnaryExpr;
struct BinaryExpr;
struct LogicalExpr;
struct CallExpr;
struct ArrayExpr;
struct IndexExpr;
struct IndexAssignExpr;

struct VarDeclStmt;
struct FunDeclStmt;
struct ExprStmt;
struct PrintStmt;
struct BlockStmt;
struct IfStmt;
struct WhileStmt;
struct ReturnStmt;

struct ExprVisitor {
  virtual ~ExprVisitor() = default;
  virtual void visit(LiteralExpr&) = 0;
  virtual void visit(VariableExpr&) = 0;
  virtual void visit(AssignExpr&) = 0;
  virtual void visit(UnaryExpr&) = 0;
  virtual void visit(BinaryExpr&) = 0;
  virtual void visit(LogicalExpr&) = 0;
  virtual void visit(CallExpr&) = 0;
  virtual void visit(ArrayExpr&) = 0;
  virtual void visit(IndexExpr&) = 0;
  virtual void visit(IndexAssignExpr&) = 0;
};

struct StmtVisitor {
  virtual ~StmtVisitor() = default;
  virtual void visit(VarDeclStmt&) = 0;
  virtual void visit(FunDeclStmt&) = 0;
  virtual void visit(ExprStmt&) = 0;
  virtual void visit(PrintStmt&) = 0;
  virtual void visit(BlockStmt&) = 0;
  virtual void visit(IfStmt&) = 0;
  virtual void visit(WhileStmt&) = 0;
  virtual void visit(ReturnStmt&) = 0;
};

struct Expr {
  SrcLoc loc;
  virtual ~Expr() = default;
  virtual void accept(ExprVisitor& v) = 0;
};

struct Stmt {
  SrcLoc loc;
  virtual ~Stmt() = default;
  virtual void accept(StmtVisitor& v) = 0;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using Program = std::vector<StmtPtr>;

struct LiteralExpr : Expr {
  LiteralValue value;
  explicit LiteralExpr(LiteralValue v) : value(std::move(v)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct VariableExpr : Expr {
  std::string name;
  explicit VariableExpr(std::string n) : name(std::move(n)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct AssignExpr : Expr {
  std::string name;
  ExprPtr value;
  AssignExpr(std::string n, ExprPtr val) : name(std::move(n)), value(std::move(val)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct UnaryExpr : Expr {
  Op op;
  ExprPtr operand;
  UnaryExpr(Op o, ExprPtr e) : op(o), operand(std::move(e)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct BinaryExpr : Expr {
  Op op;
  ExprPtr left, right;
  BinaryExpr(Op o, ExprPtr l, ExprPtr r)
      : op(o), left(std::move(l)), right(std::move(r)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct LogicalExpr : Expr {
  Op op;
  ExprPtr left, right;
  LogicalExpr(Op o, ExprPtr l, ExprPtr r)
      : op(o), left(std::move(l)), right(std::move(r)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct CallExpr : Expr {
  ExprPtr callee;
  std::vector<ExprPtr> args;
  CallExpr(ExprPtr c, std::vector<ExprPtr> a)
      : callee(std::move(c)), args(std::move(a)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct ArrayExpr : Expr {
  std::vector<ExprPtr> elements;
  explicit ArrayExpr(std::vector<ExprPtr> e) : elements(std::move(e)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct IndexExpr : Expr {
  ExprPtr object;
  ExprPtr index;
  IndexExpr(ExprPtr o, ExprPtr i) : object(std::move(o)), index(std::move(i)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct IndexAssignExpr : Expr {
  ExprPtr object;
  ExprPtr index;
  ExprPtr value;
  IndexAssignExpr(ExprPtr o, ExprPtr i, ExprPtr val)
      : object(std::move(o)), index(std::move(i)), value(std::move(val)) {}
  void accept(ExprVisitor& v) override { v.visit(*this); }
};

struct VarDeclStmt : Stmt {
  std::string name;
  ExprPtr init;
  VarDeclStmt(std::string n, ExprPtr i) : name(std::move(n)), init(std::move(i)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct FunDeclStmt : Stmt {
  std::string name;
  std::vector<std::string> params;
  std::vector<StmtPtr> body;
  FunDeclStmt(std::string n, std::vector<std::string> p, std::vector<StmtPtr> b)
      : name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct ExprStmt : Stmt {
  ExprPtr expr;
  explicit ExprStmt(ExprPtr e) : expr(std::move(e)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct PrintStmt : Stmt {
  ExprPtr expr;
  explicit PrintStmt(ExprPtr e) : expr(std::move(e)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct BlockStmt : Stmt {
  std::vector<StmtPtr> statements;
  explicit BlockStmt(std::vector<StmtPtr> s) : statements(std::move(s)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct IfStmt : Stmt {
  ExprPtr cond;
  StmtPtr thenBranch;
  StmtPtr elseBranch;
  IfStmt(ExprPtr c, StmtPtr t, StmtPtr e)
      : cond(std::move(c)), thenBranch(std::move(t)), elseBranch(std::move(e)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct WhileStmt : Stmt {
  ExprPtr cond;
  StmtPtr body;
  WhileStmt(ExprPtr c, StmtPtr b) : cond(std::move(c)), body(std::move(b)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

struct ReturnStmt : Stmt {
  ExprPtr value;
  explicit ReturnStmt(ExprPtr v) : value(std::move(v)) {}
  void accept(StmtVisitor& v) override { v.visit(*this); }
};

class AstPrinter : public ExprVisitor, public StmtVisitor {
 public:
  explicit AstPrinter(std::ostream& out) : out_(out) {}
  void print(const Program& program);
  void print(Stmt& s);
  void print(Expr& e);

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
  void line(const std::string& text);

  std::ostream& out_;
  int indent_ = 0;
};

}
