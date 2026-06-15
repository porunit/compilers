#pragma once

#include <string>

#include "ast.hpp"
#include "errors.hpp"
#include "parser.hpp"

namespace mylang {

class Driver {
 public:
  std::string filename;
  bool had_error = false;

  Program program;

  int parse(const std::string& path);

  int dumpAst(const std::string& path);

  int check(const std::string& path);

  int interpret(const std::string& path, bool optimize);

  int emitOptimized(const std::string& path);

  int tokenize(const std::string& path);

  void error(const mylang::location& loc, const std::string& msg);
  void error(const std::string& msg);

  void scan_begin();
  void scan_end();

  mylang::location location;
};

}

#define YY_DECL mylang::Parser::symbol_type yylex(mylang::Driver& drv)
YY_DECL;
