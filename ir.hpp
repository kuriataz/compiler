#pragma once

#include "instructions.hpp"

instr_store *make_store(int id, instr *address, instr *value);
instr_store *make_store(int id, instr *address, instr *value,
                        instr *arr_position);
instr_var_arg *make_var_arg(int id, iden *identifier);
instr_var *make_var(int id, iden *identifier);
instr_var *make_var(int id, iden *identifier, variable_kind v_kind);
instr_var *make_var(int id, iden *identifier, variable_kind v_kind,
                    int position);
instr_var_arr *make_var_arr(int id, iden *identifier, int first, int last);
instr_get_ptr *make_get_ptr(int id, instr *address, instr *offset,
                            int start_idx);
instr_read *make_read(int id, instr *address);
instr_write *make_write(int id, instr *address);
instr_binary *make_binary(enum binary_kind binary_kind, int id, instr *arg1,
                          instr *arg2);
instr_binary *make_binary(enum binary_kind binary_kind, int id, instr *arg2);
instr_cond *make_cond(enum condition_kind cond_kind, int id, instr *arg1,
                      instr *arg2);
instr_const *make_const(int id, long long value);
instr_half *make_half(int id, instr *arg);
instr_half *make_half(int id);

instr_load *make_load(int id, instr *address, bool mandatory_init = false);

function *make_function(const char *identifier, int id);

instr_return *make_return(int id, int fn_id);
