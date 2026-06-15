#pragma once

#include <iostream>
#include <string>

namespace mylang {

enum class Severity { Error, Warning };

inline void report(Severity sev, const std::string& where,
                   const std::string& msg) {
  std::cerr << where << ": "
            << (sev == Severity::Error ? "error: " : "warning: ")
            << msg << "\n";
}

}
