#include "value.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace mylang {

namespace {
bool isNum(const Value& v) { return std::holds_alternative<double>(v); }
bool isStr(const Value& v) { return std::holds_alternative<std::string>(v); }

[[noreturn]] void err(SrcLoc loc, std::string msg) {
  throw RuntimeError{loc, std::move(msg)};
}
}

bool isTruthy(const Value& v) {
  if (std::holds_alternative<std::nullptr_t>(v)) return false;
  if (std::holds_alternative<bool>(v)) return std::get<bool>(v);
  return true;
}

bool valuesEqual(const Value& a, const Value& b) {
  return a == b;
}

const char* typeName(const Value& v) {
  if (std::holds_alternative<std::nullptr_t>(v)) return "nil";
  if (std::holds_alternative<bool>(v)) return "boolean";
  if (std::holds_alternative<double>(v)) return "number";
  if (std::holds_alternative<std::string>(v)) return "string";
  if (std::holds_alternative<std::shared_ptr<Function>>(v)) return "function";
  return "array";
}

std::string toDisplayString(const Value& v) {
  if (std::holds_alternative<std::nullptr_t>(v)) return "nil";
  if (std::holds_alternative<bool>(v)) return std::get<bool>(v) ? "true" : "false";
  if (std::holds_alternative<double>(v)) {
    std::ostringstream os;
    os << std::setprecision(15) << std::get<double>(v);
    return os.str();
  }
  if (std::holds_alternative<std::string>(v)) return std::get<std::string>(v);
  if (std::holds_alternative<std::shared_ptr<Function>>(v))
    return "<fn " + std::get<std::shared_ptr<Function>>(v)->decl->name + ">";

  const auto& arr = std::get<std::shared_ptr<ArrayObj>>(v)->elements;
  std::string out = "[";
  for (size_t i = 0; i < arr.size(); ++i) {
    if (i) out += ", ";
    out += toDisplayString(arr[i]);
  }
  out += "]";
  return out;
}

Value applyBinary(Op op, const Value& l, const Value& r, SrcLoc loc) {
  switch (op) {
    case Op::Eq: return Value(valuesEqual(l, r));
    case Op::Ne: return Value(!valuesEqual(l, r));
    case Op::Add:
      if (isNum(l) && isNum(r)) return Value(std::get<double>(l) + std::get<double>(r));
      if (isStr(l) && isStr(r)) return Value(std::get<std::string>(l) + std::get<std::string>(r));
      err(loc, "operands of '+' must be both numbers or both strings");
    default:
      break;
  }

  if (!isNum(l) || !isNum(r))
    err(loc, std::string("operands of '") + opSymbol(op) + "' must be numbers");

  double a = std::get<double>(l);
  double b = std::get<double>(r);
  switch (op) {
    case Op::Sub: return Value(a - b);
    case Op::Mul: return Value(a * b);
    case Op::Div: if (b == 0) err(loc, "division by zero"); return Value(a / b);
    case Op::Mod: if (b == 0) err(loc, "modulo by zero"); return Value(std::fmod(a, b));
    case Op::Lt:  return Value(a < b);
    case Op::Le:  return Value(a <= b);
    case Op::Gt:  return Value(a > b);
    case Op::Ge:  return Value(a >= b);
    default:      err(loc, "invalid binary operator");
  }
}

Value applyUnary(Op op, const Value& v, SrcLoc loc) {
  if (op == Op::Not) return Value(!isTruthy(v));
  if (op == Op::Neg) {
    if (!isNum(v)) err(loc, "operand of unary '-' must be a number");
    return Value(-std::get<double>(v));
  }
  err(loc, "invalid unary operator");
}

Value literalToValue(const LiteralValue& lit) {
  return std::visit([](auto&& x) -> Value { return Value(x); }, lit);
}

LiteralValue valueToLiteral(const Value& v) {
  if (std::holds_alternative<double>(v)) return LiteralValue(std::get<double>(v));
  if (std::holds_alternative<bool>(v)) return LiteralValue(std::get<bool>(v));
  if (std::holds_alternative<std::string>(v)) return LiteralValue(std::get<std::string>(v));
  return LiteralValue(nullptr);
}

}
