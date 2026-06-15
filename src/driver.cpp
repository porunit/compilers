#include "driver.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

#include "interpreter.hpp"
#include "optimizer.hpp"
#include "semantic.hpp"

namespace mylang {

int Driver::parse(const std::string& path) {
  filename = path;
  location.initialize(&filename);
  had_error = false;

  scan_begin();
  Parser parser(*this);
  int res = parser.parse();
  scan_end();

  return res;
}

int Driver::dumpAst(const std::string& path) {
  int res = parse(path);
  if (res != 0 || had_error) return 65;
  AstPrinter printer(std::cout);
  printer.print(program);
  return 0;
}

int Driver::check(const std::string& path) {
  int res = parse(path);
  if (res != 0 || had_error) return 65;
  SemanticAnalyzer sema(filename);
  bool ok = sema.analyze(program);
  if (ok && !sema.hadWarning()) std::cout << "ok\n";
  return ok ? 0 : 65;
}

int Driver::interpret(const std::string& path, bool optimize) {
  int res = parse(path);
  if (res != 0 || had_error) return 65;
  if (optimize) {
    Optimizer opt;
    opt.optimize(program);
  }
  Interpreter interp(filename);
  return interp.run(program);
}

int Driver::emitOptimized(const std::string& path) {
  int res = parse(path);
  if (res != 0 || had_error) return 65;
  Optimizer opt;
  opt.optimize(program);
  AstPrinter printer(std::cout);
  printer.print(program);
  return 0;
}

int Driver::tokenize(const std::string& path) {
  filename = path;
  location.initialize(&filename);
  had_error = false;

  scan_begin();
  using P = mylang::Parser;
  for (;;) {
    P::symbol_type sym = yylex(*this);
    const P::symbol_kind_type kind = sym.kind();

    std::ostringstream line;
    line << sym.location << ": " << P::symbol_name(kind);
    switch (kind) {
      case P::symbol_kind::S_NUMBER:

        line << " '" << std::setprecision(15) << sym.value.as<double>() << "'";
        break;
      case P::symbol_kind::S_STRING:
      case P::symbol_kind::S_IDENT:
        line << " '" << sym.value.as<std::string>() << "'";
        break;
      default:
        break;
    }
    std::cout << line.str() << "\n";

    if (kind == P::symbol_kind::S_YYEOF) break;
  }
  scan_end();

  return had_error ? 65 : 0;
}

void Driver::error(const mylang::location& loc, const std::string& msg) {
  had_error = true;
  std::ostringstream where;
  where << loc;
  report(Severity::Error, where.str(), msg);
}

void Driver::error(const std::string& msg) {
  had_error = true;
  report(Severity::Error, filename, msg);
}

}
