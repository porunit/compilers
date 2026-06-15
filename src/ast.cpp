#include "ast.hpp"

#include <iomanip>
#include <sstream>

namespace mylang {

const char* opSymbol(Op op) {
  switch (op) {
    case Op::Add: return "+";
    case Op::Sub: return "-";
    case Op::Mul: return "*";
    case Op::Div: return "/";
    case Op::Mod: return "%";
    case Op::Eq:  return "==";
    case Op::Ne:  return "!=";
    case Op::Lt:  return "<";
    case Op::Le:  return "<=";
    case Op::Gt:  return ">";
    case Op::Ge:  return ">=";
    case Op::And: return "&&";
    case Op::Or:  return "||";
    case Op::Neg: return "-";
    case Op::Not: return "!";
  }
  return "?";
}

namespace {

std::string escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    switch (c) {
      case '\n': out += "\\n"; break;
      case '\t': out += "\\t"; break;
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      default:   out += c;
    }
  }
  return out;
}

std::string literalToString(const LiteralValue& v) {
  if (std::holds_alternative<std::nullptr_t>(v)) return "nil";
  if (std::holds_alternative<bool>(v)) return std::get<bool>(v) ? "true" : "false";
  if (std::holds_alternative<double>(v)) {
    std::ostringstream os;
    os << std::setprecision(15) << std::get<double>(v);
    return os.str();
  }
  return "\"" + escape(std::get<std::string>(v)) + "\"";
}

}

void AstPrinter::line(const std::string& text) {
  out_ << std::string(static_cast<size_t>(indent_) * 2, ' ') << text << "\n";
}

void AstPrinter::print(const Program& program) {
  for (const auto& s : program) print(*s);
}

void AstPrinter::print(Stmt& s) { s.accept(*this); }
void AstPrinter::print(Expr& e) { e.accept(*this); }

void AstPrinter::visit(LiteralExpr& e) { line("Literal " + literalToString(e.value)); }

void AstPrinter::visit(VariableExpr& e) { line("Variable '" + e.name + "'"); }

void AstPrinter::visit(AssignExpr& e) {
  line("Assign '" + e.name + "'");
  indent_++; print(*e.value); indent_--;
}

void AstPrinter::visit(UnaryExpr& e) {
  line(std::string("Unary ") + opSymbol(e.op));
  indent_++; print(*e.operand); indent_--;
}

void AstPrinter::visit(BinaryExpr& e) {
  line(std::string("Binary ") + opSymbol(e.op));
  indent_++; print(*e.left); print(*e.right); indent_--;
}

void AstPrinter::visit(LogicalExpr& e) {
  line(std::string("Logical ") + opSymbol(e.op));
  indent_++; print(*e.left); print(*e.right); indent_--;
}

void AstPrinter::visit(CallExpr& e) {
  line("Call");
  indent_++;
  line("callee:");  indent_++; print(*e.callee); indent_--;
  if (!e.args.empty()) {
    line("args:");
    indent_++;
    for (const auto& a : e.args) print(*a);
    indent_--;
  }
  indent_--;
}

void AstPrinter::visit(ArrayExpr& e) {
  line("Array");
  indent_++;
  for (const auto& el : e.elements) print(*el);
  indent_--;
}

void AstPrinter::visit(IndexExpr& e) {
  line("Index");
  indent_++;
  line("object:"); indent_++; print(*e.object); indent_--;
  line("index:");  indent_++; print(*e.index);  indent_--;
  indent_--;
}

void AstPrinter::visit(IndexAssignExpr& e) {
  line("IndexAssign");
  indent_++;
  line("object:"); indent_++; print(*e.object); indent_--;
  line("index:");  indent_++; print(*e.index);  indent_--;
  line("value:");  indent_++; print(*e.value);  indent_--;
  indent_--;
}

void AstPrinter::visit(VarDeclStmt& s) {
  line("VarDecl '" + s.name + "'");
  if (s.init) { indent_++; print(*s.init); indent_--; }
}

void AstPrinter::visit(FunDeclStmt& s) {
  std::string params;
  for (size_t i = 0; i < s.params.size(); ++i) {
    if (i) params += ", ";
    params += s.params[i];
  }
  line("FunDecl '" + s.name + "' (" + params + ")");
  indent_++;
  for (const auto& st : s.body) print(*st);
  indent_--;
}

void AstPrinter::visit(ExprStmt& s) {
  line("ExprStmt");
  indent_++; print(*s.expr); indent_--;
}

void AstPrinter::visit(PrintStmt& s) {
  line("Print");
  indent_++; print(*s.expr); indent_--;
}

void AstPrinter::visit(BlockStmt& s) {
  line("Block");
  indent_++;
  for (const auto& st : s.statements) print(*st);
  indent_--;
}

void AstPrinter::visit(IfStmt& s) {
  line("If");
  indent_++;
  line("cond:"); indent_++; print(*s.cond); indent_--;
  line("then:"); indent_++; print(*s.thenBranch); indent_--;
  if (s.elseBranch) {
    line("else:"); indent_++; print(*s.elseBranch); indent_--;
  }
  indent_--;
}

void AstPrinter::visit(WhileStmt& s) {
  line("While");
  indent_++;
  line("cond:"); indent_++; print(*s.cond); indent_--;
  line("body:"); indent_++; print(*s.body); indent_--;
  indent_--;
}

void AstPrinter::visit(ReturnStmt& s) {
  line("Return");
  if (s.value) { indent_++; print(*s.value); indent_--; }
}

}
