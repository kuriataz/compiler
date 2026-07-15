#pragma once

#include <algorithm>
#include <vector>

enum struct VM_instr_kind {
  vm_get,
  vm_put,
  vm_load,
  vm_store,
  vm_loadi,
  vm_storei,
  vm_add,
  vm_sub,
  vm_addi,
  vm_subi,
  vm_set,
  vm_half,
  vm_jump,
  vm_jpos,
  vm_jzero,
  vm_jneg,
  vm_rtrn,
  vm_halt
};

struct VM_var {
  long long id;
  bool init = false;
  bool as_param = false;

  VM_var(long long id) : id(id) {}

  void initialize() { init = true; }
};

struct cell {
  long long id;

  cell(long long id) : id(id) {}
};

struct VM_instr {
  long long id;
  VM_instr_kind kind;
  std::vector<VM_instr *> args;

  VM_instr(long long id, VM_instr_kind kind) : id(id), kind(kind) {}

  // ~VM_instr() {
  //   for (auto arg : args) {
  //     delete arg;
  //   }
  // }

  void add_arg(VM_instr *arg) { args.push_back(arg); }
  void remove_arg(VM_instr *arg) {
    auto it = std::find(args.begin(), args.end(), arg);
    if (it != args.end()) {
      args.erase(it);
    }
  }
};

struct VM_get : public VM_instr {
  cell *address;

  VM_get(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_get), address(address) {}
};

struct VM_put : public VM_instr {
  cell *address;

  VM_put(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_put), address(address) {}
};

struct VM_load : public VM_instr {
  cell *address;

  VM_load(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_load), address(address) {}
};

struct VM_store : public VM_instr {
  cell *address;

  VM_store(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_store), address(address) {}
};

struct VM_loadi : public VM_instr {
  cell *address;

  VM_loadi(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_loadi), address(address) {}
};

struct VM_storei : public VM_instr {
  cell *address;

  VM_storei(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_storei), address(address) {}
};

struct VM_add : public VM_instr {
  cell *address;
  VM_add(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_add), address(address) {}
};

struct VM_sub : public VM_instr {
  cell *address;
  VM_sub(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_sub), address(address) {}
};

struct VM_addi : public VM_instr {
  cell *address;

  VM_addi(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_addi), address(address) {}
};

struct VM_subi : public VM_instr {
  cell *address;

  VM_subi(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_subi), address(address) {}
};

struct VM_set : public VM_instr {
  long long value;

  VM_set(long long id, long long value)
      : VM_instr(id, VM_instr_kind::vm_set), value(value) {}
};

struct VM_half : public VM_instr {
  VM_half(long long id) : VM_instr(id, VM_instr_kind::vm_half) {}
};

struct VM_jump : public VM_instr {
  int target;

  VM_jump(long long id, int target)
      : VM_instr(id, VM_instr_kind::vm_jump), target(target) {}
};

struct VM_jpos : public VM_jump {
  int target;
  VM_jpos(long long id, int target) : VM_jump(id, target) {
    this->kind = VM_instr_kind::vm_jpos;
  }
};

struct VM_jzero : public VM_jump {
  int target;
  VM_jzero(long long id, int target) : VM_jump(id, target) {
    this->kind = VM_instr_kind::vm_jzero;
  }
};

struct VM_jneg : public VM_jump {
  int target;
  VM_jneg(long long id, int target) : VM_jump(id, target) {
    this->kind = VM_instr_kind::vm_jneg;
  }
};

struct VM_rtrn : public VM_instr {
  cell *address;
  VM_rtrn(long long id, cell *address)
      : VM_instr(id, VM_instr_kind::vm_rtrn), address(address) {}
};

struct VM_halt : public VM_instr {
  VM_halt(long long id) : VM_instr(id, VM_instr_kind::vm_halt) {}
};
