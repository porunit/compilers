#include <iostream>
#include <string>

#include "driver.hpp"

namespace {
void usage(const char* prog) {
  std::cerr << "usage: " << prog
            << " [--tokens|--ast|--check|--no-opt|--emit-opt] <file.lang>\n";
}
}

int main(int argc, char** argv) {
  std::string path;
  bool dump_tokens = false;
  bool dump_ast = false;
  bool do_check = false;
  bool emit_opt = false;
  bool no_opt = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--tokens") {
      dump_tokens = true;
    } else if (arg == "--ast") {
      dump_ast = true;
    } else if (arg == "--check") {
      do_check = true;
    } else if (arg == "--emit-opt") {
      emit_opt = true;
    } else if (arg == "--no-opt") {
      no_opt = true;
    } else if (arg.rfind("--", 0) == 0) {
      continue;
    } else {
      path = arg;
    }
  }
  if (path.empty()) {
    usage(argv[0]);
    return 64;
  }

  mylang::Driver drv;

  if (dump_tokens) {
    int res = drv.tokenize(path);
    return (res != 0 || drv.had_error) ? 65 : 0;
  }

  if (dump_ast) {
    return drv.dumpAst(path);
  }

  if (do_check) {
    return drv.check(path);
  }

  if (emit_opt) {
    return drv.emitOptimized(path);
  }

  return drv.interpret(path, !no_opt);
}
