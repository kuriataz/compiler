#pragma once

#include "instructions.hpp"
#include <string>
#include <vector>

struct decl {
  declaration_kind decl_kind = declaration_kind::e_single;
  iden *identifier;
  int first = 0;
  int last = 0;
  int size = 0;

  decl(iden *identifier) : identifier(identifier) {}

  decl(iden *identifier, int first, int last)
      : identifier(identifier), first(first), last(last) {
    if (first > last) {

      std::cerr << "Error: first > last\n";
    }
    size = last - first;
    identifier->start_idx = first;
    decl_kind = declaration_kind::e_array;
  }
};

struct argument {
  std::string name;
  argument_kind arg_kind;

  argument(std::string name, argument_kind arg_kind)
      : name(name), arg_kind(arg_kind) {}
};

struct val {
  val_kind v_kind;
  std::string name;
  iden *identifier = nullptr;

  val(val_kind v_kind, iden *identifier)
      : v_kind(v_kind), name(identifier->name), identifier(identifier) {}
  val(val_kind v_kind, long long name)
      : v_kind(v_kind), name(std::to_string(name)) {}
};

struct expr {
  binary_kind bin_kind = binary_kind::e_not_bin;
  int id;
  std::string string_id;
  val *value = nullptr;
  val *value1 = nullptr;
  val *value2 = nullptr;

  expr() = default;
  expr(int id, val *value) : id(id), value(value) {
    this->string_id = "expr" + std::to_string(id);
  }

  expr(binary_kind bin_kind, int id, val *value1, val *value2)
      : bin_kind(bin_kind), id(id), value1(value1), value2(value2) {
    this->value = new val(val_kind::e_number,
                          new iden((value1->name + "," + value2->name).data()));
    this->string_id = "expr" + std::to_string(id); // maybe not needed
  }
};

struct cond {
  condition_kind cond_kind;
  int id;
  std::string string_id;
  val *value1;
  val *value2;

  cond(condition_kind cond_kind, int id, val *value1, val *value2)
      : cond_kind(cond_kind), id(id), value1(value1), value2(value2) {
    this->string_id = "cond" + std::to_string(id);
  }
};

struct call {
  std::string identifier;
  std::vector<char *> args;

  call(char *identifier, std::vector<char *> *args)
      : identifier(identifier), args(*args) {}

  ~call() {
    for (auto a : args) {
      delete a;
    }
  }
};
