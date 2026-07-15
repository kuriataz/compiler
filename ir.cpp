#include "ir.hpp"
#include "instructions.hpp"
#include <cstdlib>
#include <string>

instr_store *make_store(int id, instr *address, instr *value) {
  instr_store *store = new instr_store(id, address, value);
  return store;
}

instr_load *make_load(int id, instr *address, bool mandatory_init) {
  if (address == nullptr) {
    std::cerr << "Error: undeclared variable" << "\n";
    exit(EXIT_FAILURE);
  }
  if (dynamic_cast<instr_var_arr *>(address)) {
    std::cerr << "Error: wrong array usage\n";
    exit(EXIT_FAILURE);
  } else if (dynamic_cast<instr_var_arg *>(address)) {
    // instr_var_arg *a = static_cast<instr_var_arg *>(address);
    // if (a->v_kind == variable_kind::e_array) {
    //   std::cerr << "Error: wrong arg array usage\n";
    //   // exit(EXIT_FAILURE);
    // }
  }

  instr_load *load = new instr_load(id, address, mandatory_init);
  return load;
}

instr_var_arg *make_var_arg(int id, iden *identifier) {
  instr_var_arg *var =
      new instr_var_arg(id, identifier, variable_kind::e_single);
  return var;
}

instr_var *make_var(int id, iden *identifier) {
  instr_var *var = new instr_var(id, identifier, variable_kind::e_single);
  return var;
}
instr_var *make_var(int id, iden *identifier, variable_kind v_kind) {
  instr_var *var = new instr_var(id, identifier, v_kind);
  return var;
}
instr_var *make_var(int id, iden *identifier, variable_kind v_kind,
                    int position) {
  instr_var *var = new instr_var(id, identifier, v_kind, position);
  return var;
}

instr_var_arr *make_var_arr(int id, iden *identifier, int first, int last) {
  instr_var_arr *var =
      new instr_var_arr(id, identifier, first, last, variable_kind::e_array);
  return var;
}

instr_get_ptr *make_get_ptr(int id, instr *address, instr *offset,
                            int start_idx) {
  instr_get_ptr *ptr = new instr_get_ptr(id, address, offset, start_idx);
  return ptr;
}

instr_const *make_const(int id, long long value) {
  instr_const *constant = new instr_const(id, value);
  return constant;
}

instr_read *make_read(int id, instr *address) {
  instr_read *read = new instr_read(id, address);
  return read;
}

instr_write *make_write(int id, instr *address) {
  instr_write *write = new instr_write(id, address);
  return write;
}

instr_return *make_return(int id, int fn_id) {
  instr_return *ret = new instr_return(id, fn_id);
  return ret;
}

instr_binary *make_binary(enum binary_kind binary_kind, int id, instr *arg1,
                          instr *arg2) {
  instr_binary *binary = new instr_binary(binary_kind, id, arg1, arg2);
  return binary;
}
instr_binary *make_binary(enum binary_kind binary_kind, int id, instr *arg2) {
  instr_binary *binary = new instr_binary(binary_kind, id, arg2);
  return binary;
}
instr_half *make_half(int id, instr *arg) {
  instr_half *half = new instr_half(id, arg);
  return half;
}
instr_half *make_half(int id) {
  instr_half *half = new instr_half(id);
  return half;
}
instr_cond *make_cond(enum condition_kind cond_kind, int id, instr *arg1,
                      instr *arg2) {
  instr_cond *cond = new instr_cond(cond_kind, id, arg1, arg2);
  return cond;
}

function *make_function(const char *identifier, int id) {
  function *f = new function(identifier, id);
  return f;
}
