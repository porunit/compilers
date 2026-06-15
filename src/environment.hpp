#pragma once

#include <string>
#include <unordered_map>

#include "value.hpp"

namespace mylang {

class Environment {
 public:
  explicit Environment(Environment* enclosing = nullptr) : enclosing_(enclosing) {}

  void define(const std::string& name, Value v) { vars_[name] = std::move(v); }

  bool isDefined(const std::string& name) const {
    if (vars_.count(name)) return true;
    return enclosing_ ? enclosing_->isDefined(name) : false;
  }

  Value get(const std::string& name, SrcLoc loc) const {
    auto it = vars_.find(name);
    if (it != vars_.end()) return it->second;
    if (enclosing_) return enclosing_->get(name, loc);
    throw RuntimeError{loc, "undefined variable '" + name + "'"};
  }

  void assign(const std::string& name, Value v, SrcLoc loc) {
    auto it = vars_.find(name);
    if (it != vars_.end()) {
      it->second = std::move(v);
      return;
    }
    if (enclosing_) {
      enclosing_->assign(name, std::move(v), loc);
      return;
    }
    throw RuntimeError{loc, "undefined variable '" + name + "'"};
  }

 private:
  std::unordered_map<std::string, Value> vars_;
  Environment* enclosing_;
};

}
