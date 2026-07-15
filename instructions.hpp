#pragma once

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdio.h>
#include <string>
#include <vector>

#define CELL_0 10
#define CELL_1 11
#define CELL_NEG_1 12

enum struct instr_kind {
  e_binary,
  e_branch_c,
  e_branch_u,
  e_store,
  e_call,
  e_var,
  e_var_arg,
  e_read,
  e_get_ptr,
  e_load,
  e_cond,
  e_write,
  e_set_arg,
  e_return,
  e_main,
  e_for,
  e_for_block,
  e_half,
  e_const
};

enum struct condition_kind { e_le, e_gr, e_eq, e_neq, e_geq, e_leq, e_zero };

enum struct variable_kind { e_single, e_array };

enum struct declaration_kind { e_single, e_array };

enum struct binary_kind { e_mul, e_div, e_add, e_sub, e_mod, e_not_bin };

enum struct identifier_kind { e_array, e_single };

enum struct argument_kind { e_single, e_array };

enum struct val_kind { e_identifier, e_number };

struct iden {
  identifier_kind iden_kind = identifier_kind::e_single;
  char *name;
  std::string position = "";
  int start_idx = 0;
  bool from_num = false;

  iden(char *name) : name(name) {}

  iden(char *name, std::string position) : name(name), position(position) {
    iden_kind = identifier_kind::e_array;
  }

  iden(char *name, int position)
      : name(name), position(std::to_string(position)) {
    iden_kind = identifier_kind::e_array;
    from_num = true;
  }

  ~iden() { delete[] name; }
};

struct instr {
  instr_kind kind;
  int id;
  int line = 0;
  std::vector<instr *> uses;
  instr *next;
  instr *prev;

  long long value = 0;
  bool set_value = false;

  instr(instr_kind kind, int id) : kind(kind), id(id) {}

  virtual ~instr() = default;

  void remove_use(instr *i) {
    uses.erase(std::remove(uses.begin(), uses.end(), i), uses.end());
  }
  void add_use(instr *i) { uses.push_back(i); }
};

std::ostream &operator<<(std::ostream &os, const instr &i);
std::string to_string(instr_kind kind);

struct instr_binary : public instr {

  enum binary_kind b_kind;

  instr *arg1;
  instr *arg2;

  instr_binary(enum binary_kind binary_kind, int id, instr *arg1, instr *arg2)
      : instr(instr_kind::e_binary, id), b_kind(binary_kind), arg1(arg1),
        arg2(arg2) {
    arg1->uses.push_back(this);
    arg2->uses.push_back(this);
  }
  instr_binary(enum binary_kind binary_kind, int id, instr *arg2)
      : instr(instr_kind::e_binary, id), b_kind(binary_kind), arg2(arg2) {
    arg1 = nullptr;
    arg2->uses.push_back(this);
  }
};

struct instr_cond : public instr {

  enum condition_kind cond_kind;

  instr *arg1;
  instr *arg2 = nullptr;

  instr_cond(enum condition_kind cond_kind, int id, instr *arg1, instr *arg2)
      : instr(instr_kind::e_cond, id), cond_kind(cond_kind), arg1(arg1),
        arg2(arg2) {
    arg1->uses.push_back(this);
    arg2->uses.push_back(this);
  }
  instr_cond(enum condition_kind cond_kind, int id, instr *arg1)
      : instr(instr_kind::e_cond, id), cond_kind(cond_kind), arg1(arg1) {
    if (cond_kind != condition_kind::e_zero) {
      std::cerr << "Error: wrong condition\n";
      exit(EXIT_FAILURE);
    }
    arg1->uses.push_back(this);
  }
};

struct instr_get_ptr : instr {
  instr *array;
  instr *offset;

  instr_get_ptr(int id, instr *array, instr *offset, int first)
      : instr(instr_kind::e_get_ptr, id), array(array), offset(offset) {
    array->uses.push_back(this);
    // this->uses.push_back(array);
    offset->uses.push_back(this);
  }
};

struct instr_store : public instr {
  instr *address;
  instr *value;
  bool need_load = true;

  instr_store(int id, instr *address, instr *value)
      : instr(instr_kind::e_store, id), address(address), value(value) {
    this->uses.push_back(address);
    // address->uses.push_back(this);
    value->uses.push_back(this);
    if (address->kind == instr_kind::e_get_ptr) {
      address->uses.push_back(this);
    }
  }
  instr_store(int id, instr *address, instr *value, bool need_load)
      : instr(instr_kind::e_store, id), address(address), value(value),
        need_load(need_load) {
    this->uses.push_back(address);
    // address->uses.push_back(this);
    value->uses.push_back(this);
    if (address->kind == instr_kind::e_get_ptr) {
      address->uses.push_back(this);
    }
    if (address->kind == instr_kind::e_var_arg) {
      address->uses.push_back(this);
    }
  }
};

struct instr_load : public instr {
  instr *address;
  bool mandatory_init = false;

  instr_load(int id, instr *address, bool mandatory_init)
      : instr(instr_kind::e_load, id), address(address),
        mandatory_init(mandatory_init) {
    // this->uses.push_back(address);
    address->uses.push_back(this);
  }
};

struct instr_read : public instr {
  instr *address;

  instr_read(int id, instr *address)
      : instr(instr_kind::e_read, id), address(address) {
    address->uses.push_back(this);
    // this->uses.push_back(address);
    this->uses.push_back(this); // input must be the same
  }
};
struct instr_write : public instr {
  instr *address;

  instr_write(int id, instr *address)
      : instr(instr_kind::e_write, id), address(address) {
    this->uses.push_back(this);
    address->uses.push_back(this);
    if (address->kind == instr_kind::e_get_ptr) {
      instr_get_ptr *p = static_cast<instr_get_ptr *>(address);
      p->array->uses.push_back(this);
    } else if (address->kind == instr_kind::e_load) {
      instr_load *l = static_cast<instr_load *>(address);
      l->address->uses.push_back(this);
    }
  }
};

struct instr_var : public instr {
  variable_kind v_kind;
  iden *identifier;
  int position = 0;
  bool from_const = false;

  instr_var(int id, iden *identifier, variable_kind v_kind)
      : instr(instr_kind::e_var, id), v_kind(v_kind), identifier(identifier) {}

  instr_var(int id, iden *identifier, variable_kind v_kind, int position)
      : instr(instr_kind::e_var, id), v_kind(v_kind), identifier(identifier),
        position(position) {}
};

struct instr_var_arg : public instr {
  variable_kind v_kind;
  iden *identifier;
  long long int position = 0;
  bool from_const = false;

  instr_var_arg(int id, iden *identifier, variable_kind v_kind)
      : instr(instr_kind::e_var_arg, id), v_kind(v_kind),
        identifier(identifier) {}

  instr_var_arg(int id, iden *identifier, variable_kind v_kind, int position)
      : instr(instr_kind::e_var_arg, id), v_kind(v_kind),
        identifier(identifier), position(position) {}
};

struct instr_var_arr : public instr_var {
  int first;
  int last;
  size_t size;

  instr_var_arr(int id, iden *identifier, int first, int last,
                variable_kind v_kind)
      : instr_var(id, identifier, v_kind), first(first), last(last) {
    if (first > last) {
      std::cerr << "Error: first > last\n";
      exit(EXIT_FAILURE);
    }
    this->size = last - first;
  }

  instr_var *get_element(int position);
};

struct instr_const : public instr {
  const long long value;
  bool need_store = true;

  instr_const(int id, long long value)
      : instr(instr_kind::e_const, id), value(value) {}

  instr_const(int id, long long value, bool need_store)
      : instr(instr_kind::e_const, id), value(value), need_store(need_store) {}
};

struct instr_set_arg : public instr {
  instr *param;
  instr *arg;

  instr_set_arg(int id, instr *param, instr *arg)
      : instr(instr_kind::e_set_arg, id), param(param), arg(arg) {
    param->uses.push_back(this);
    arg->uses.push_back(this);
    this->uses.push_back(this);
  }
};

struct instr_return : public instr {
  // instr *address;
  int fn_id;

  instr_return(int id, int fn_id)
      : instr(instr_kind::e_return, id), fn_id(fn_id) {
    // address->uses.push_back(this);
    this->uses.push_back(this);
  }
};

struct instr_half : public instr {
  instr *arg;
  instr_half(int id, instr *arg) : instr(instr_kind::e_half, id), arg(arg) {
    arg->uses.push_back(this);
  }
  instr_half(int id) : instr(instr_kind::e_half, id) { arg = nullptr; }
};

struct instr_main : public instr {
  instr_main(int id) : instr(instr_kind::e_main, id) {
    this->uses.push_back(this);
  }
};
struct instr_for : public instr {
  bool start;
  bool down = false;
  char *name;

  instr_for(int id, char *name, bool start)
      : instr(instr_kind::e_for, id), start(start), name(name) {
    this->uses.push_back(this);
  }
};

struct instr_for_block : public instr {
  bool start;
  char *name;

  instr_for_block(int id, char *name, bool start)
      : instr(instr_kind::e_for_block, id), start(start), name(name) {
    this->uses.push_back(this);
  }
};

struct for_data {
  int header = 0;
  int for_start = 0;
  int for_end = 0;
  int update = 0;
  int check = 0;

  long long from = 0;
  long long to = 0;
  long long iters = 0;

  bool set_from_to = false;
  bool need_iter = false;
  char *iden_name;

  void clear() {
    header = 0;
    for_start = 0;
    for_end = 0;
    update = 0;
    check = 0;
    from = 0;
    to = 0;
    iters = 0;
  }
};

struct block {
  int id;
  instr *head;
  bool has_return = false;
  int size = 0;
  bool is_entry = false;
  bool is_rtrn = false;
  bool is_main = false;

  block(int id) : id(id), head(nullptr) {}
  block(int id, instr *i) : id(id), head(i) {
    head->next = head;
    head->prev = head;
  }

  void print();
  void append(instr *i);
};

struct function {
  std::string identifier;
  int id;
  std::vector<instr_var_arg *> params;
  std::vector<int> array_params;
  std::vector<instr_var *> locals;
  std::vector<instr *> uses;
  block *entry_block = nullptr;

  function(std::string identifier, int id) : identifier(identifier), id(id) {}

  bool check_vars() {
    for (auto p : params) {
      for (auto l : locals) {
        if (std::strcmp(l->identifier->name, p->identifier->name) == 0) {
          return false;
        }
      }
    }
    return true;
  }

  void add_local(instr_var *var) { locals.push_back(var); }
  void add_param(instr_var_arg *var) { params.push_back(var); }
  void add_array_param(int id) { array_params.push_back(id); }
  void set_entry_block(block *b) {
    entry_block = b;
    b->is_entry = true;
  }
};

struct instr_call : public instr {
  block *fn_block;
  function *fn;

  instr_call(int id, block *fn_block, function *fn)
      : instr(instr_kind::e_call, id), fn_block(fn_block), fn(fn) {
    fn->uses.push_back(this);
    this->uses.push_back(this);
  }
};
