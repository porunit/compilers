#pragma once

#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "ast.hpp"

namespace mylang {

struct Function {
  FunDeclStmt* decl;
};

struct ArrayObj;

using Value = std::variant<std::nullptr_t, double, bool, std::string,
                           std::shared_ptr<Function>, std::shared_ptr<ArrayObj>>;

struct ArrayObj {
  std::vector<Value> elements;
};

struct RuntimeError {
  SrcLoc loc;
  std::string message;
};

bool isTruthy(const Value& v);
bool valuesEqual(const Value& a, const Value& b);
std::string toDisplayString(const Value& v);
const char* typeName(const Value& v);

Value applyBinary(Op op, const Value& l, const Value& r, SrcLoc loc);
Value applyUnary(Op op, const Value& v, SrcLoc loc);

Value literalToValue(const LiteralValue& lit);
LiteralValue valueToLiteral(const Value& v);

}
