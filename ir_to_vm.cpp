#include "ir_to_vm.hpp"
#include "blocks.hpp"
#include "instructions.hpp"
#include "vm_instructions.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <unordered_map>
#include <vector>

static std::vector<int> var_args;
static std::vector<int> indirect_ids;
static std::unordered_map<int, int> load_map;
static std::map<int, condition_kind> conditions;

void generate_mul(VM_builder &builder, instr_binary *i_binary) {
  cell *result = builder.make_cell(i_binary->id);
  cell *a = builder.make_cell(load_map[i_binary->arg1->id]);
  cell *b = builder.make_cell(load_map[i_binary->arg2->id]);
  cell *temp_a = builder.get_raw_cell(1);
  cell *temp_b = builder.get_raw_cell(2);
  cell *temp_result = builder.get_raw_cell(3);
  cell *modulo = builder.get_raw_cell(4);

  cell *zero = builder.get_raw_cell(CELL_0);

  builder.make_load(zero);
  builder.make_store(result);

  builder.make_load(a);
  builder.make_store(temp_a);

  builder.make_load(b);
  builder.make_store(temp_b);
  builder.make_jzero(25);

  builder.make_jpos(7); // changed from 5
  builder.make_load(zero);
  builder.make_store(temp_b);
  builder.make_sub(b);
  builder.make_store(temp_b);
  // now b is positive

  builder.make_load(temp_b);
  builder.make_jzero(20);

  // is b odd?
  builder.make_load(temp_b);
  builder.make_half();
  builder.make_store(modulo);
  builder.make_add(modulo);
  builder.make_store(modulo); // may be removed
  builder.make_sub(temp_b);
  builder.make_jzero(4); // skip add

  builder.make_load(result);
  builder.make_add(temp_a);
  builder.make_store(result);

  // a *= 2
  builder.make_load(temp_a);
  builder.make_add(temp_a);
  builder.make_store(temp_a);

  // b /= 2
  builder.make_load(temp_b);
  builder.make_half();
  builder.make_store(temp_b);
  builder.make_jump(-18);

  // jump here if arg2 is 0
  builder.make_load(zero);
  builder.make_store(result);

  // set sign
  builder.make_load(b);
  builder.make_jpos(7);
  builder.make_load(result);
  builder.make_store(temp_result);
  builder.make_load(zero);
  builder.make_store(result);
  builder.make_sub(temp_result);

  builder.make_store(result);
  builder.make_load(result);
}

void generate_div(VM_builder &builder, instr_binary *i_binary) {
  cell *a = builder.make_cell(load_map[i_binary->arg1->id]);
  cell *b = builder.make_cell(load_map[i_binary->arg2->id]);

  cell *sign_a = builder.get_raw_cell(2);
  cell *sign_b = builder.get_raw_cell(3);

  cell *zero = builder.get_raw_cell(CELL_0);
  cell *one = builder.get_raw_cell(CELL_1);
  cell *neg_one = builder.get_raw_cell(CELL_NEG_1);

  cell *result = builder.make_cell(i_binary->id);
  builder.make_load(zero);
  builder.make_store(result);

  builder.make_load(one);
  builder.make_store(sign_a);
  // builder.make_load(one); // unnecessary
  builder.make_store(sign_b);

  cell *power = builder.get_raw_cell(7);
  // builder.make_load(one);
  builder.make_store(power);

  cell *a_temp = builder.get_raw_cell(4);
  builder.make_load(a);
  // check sign: if a < 0
  builder.make_jneg(3);
  builder.make_store(a_temp);
  builder.make_jump(6);
  builder.make_load(zero);
  builder.make_sub(a);
  builder.make_store(a_temp);

  builder.make_load(neg_one);
  builder.make_store(sign_a);

  cell *b_temp = builder.get_raw_cell(5);
  cell *b_temp_copy = builder.get_raw_cell(6);
  builder.make_load(b);
  // check sign: if b < 0
  builder.make_jzero(52); // result is 0
  builder.make_jneg(4);
  builder.make_store(b_temp);
  builder.make_store(b_temp_copy);
  builder.make_jump(7);
  builder.make_load(zero);
  builder.make_sub(b);
  builder.make_store(b_temp);
  builder.make_store(b_temp_copy);

  builder.make_load(neg_one);
  builder.make_store(sign_b);

  // cell *result = builder.make_cell(i_binary->id);
  // builder.make_load(zero);
  // builder.make_store(result);

  // set max power
  builder.make_load(b_temp);
  builder.make_add(b_temp);
  builder.make_store(b_temp);
  // check if temp_b > a --> temp_b - a > 0
  builder.make_sub(a_temp);
  builder.make_jpos(5); // jump do division and half temp_b

  builder.make_load(power);
  builder.make_add(power);
  builder.make_store(power);
  builder.make_jump(-8);

  builder.make_load(b_temp);
  builder.make_half();
  builder.make_store(b_temp);

  builder.make_jump(2); // skip load

  // division
  builder.make_load(b_temp);
  // check if b_temp > a_temp --> b_temp - a_temp > 0
  builder.make_sub(a_temp);
  builder.make_jpos(7); // half power and b_temp
  builder.make_load(a_temp);
  builder.make_sub(b_temp);
  builder.make_store(a_temp);

  builder.make_load(result);
  builder.make_add(power);
  builder.make_store(result);

  builder.make_load(b_temp);
  builder.make_half();
  builder.make_store(b_temp);
  // check if temp_b < b --> temp_b - b < 0
  builder.make_sub(b_temp_copy);
  builder.make_jneg(5);

  builder.make_load(power);
  builder.make_half();
  builder.make_store(power);

  builder.make_jump(-17);

  // set result's sign
  builder.make_load(sign_a);
  builder.make_add(sign_b);
  // if sign_a + sign_b == 0 then result is negative
  builder.make_jzero(2);
  builder.make_jump(8);

  builder.make_load(a_temp);
  builder.make_jzero(3);
  builder.make_load(neg_one);
  builder.make_jump(2);
  builder.make_load(zero);
  builder.make_sub(result);
  builder.make_store(result);

  builder.make_load(result);
}

void generate_mod(VM_builder &builder, instr_binary *i_binary) {
  cell *a = builder.make_cell(load_map[i_binary->arg1->id]);
  cell *b = builder.make_cell(load_map[i_binary->arg2->id]);

  cell *sign_a = builder.get_raw_cell(2);
  cell *sign_b = builder.get_raw_cell(3);

  cell *zero = builder.get_raw_cell(CELL_0);
  cell *one = builder.get_raw_cell(CELL_1);
  cell *neg_one = builder.get_raw_cell(CELL_NEG_1);

  cell *result = builder.make_cell(i_binary->id);
  builder.make_load(zero);
  builder.make_store(result);

  builder.make_load(one);
  builder.make_store(sign_a);
  // builder.make_load(one);
  builder.make_store(sign_b);

  cell *power = builder.get_raw_cell(7);
  // builder.make_load(one);
  builder.make_store(power);

  cell *a_temp = builder.get_raw_cell(4);
  builder.make_load(a);
  // check sign: if a < 0
  builder.make_jneg(3);
  builder.make_store(a_temp);
  builder.make_jump(6);
  builder.make_load(zero);
  builder.make_sub(a);
  builder.make_store(a_temp);

  builder.make_load(neg_one);
  builder.make_store(sign_a);

  cell *b_temp = builder.get_raw_cell(5);
  cell *b_temp_copy = builder.get_raw_cell(6);
  builder.make_load(b);
  // check sign: if b < 0
  builder.make_jzero(55); // result is 0
  builder.make_jneg(4);
  builder.make_store(b_temp);
  builder.make_store(b_temp_copy);
  builder.make_jump(8);
  builder.make_load(zero);
  builder.make_sub(b);
  builder.make_store(b_temp);
  builder.make_store(b_temp_copy);

  builder.make_load(neg_one);
  builder.make_store(sign_b);

  // set max power
  builder.make_load(b_temp);
  builder.make_add(b_temp);
  builder.make_store(b_temp);
  // check if temp_b > a --> temp_b - a > 0
  builder.make_sub(a_temp);
  builder.make_jpos(5); // jump do division and half temp_b

  builder.make_load(power);
  builder.make_add(power);
  builder.make_store(power);
  builder.make_jump(-8);

  builder.make_load(b_temp);
  builder.make_half();
  builder.make_store(b_temp);

  builder.make_jump(2); // skip load

  // division
  builder.make_load(b_temp);
  // check if b_temp > a --> b_temp - a > 0
  builder.make_sub(a_temp);
  builder.make_jzero(28); // reminder = 0
  builder.make_jpos(4);   // half power and b_temp
  builder.make_load(a_temp);
  builder.make_sub(b_temp);
  builder.make_store(a_temp);

  // builder.make_jump(2); // skip load

  builder.make_load(b_temp);
  builder.make_half();
  builder.make_store(b_temp);
  // check if temp_b < b --> temp_b - b < 0
  builder.make_sub(b_temp_copy);
  builder.make_jneg(5);

  builder.make_load(power);
  builder.make_half();
  builder.make_store(power);

  builder.make_jump(-15);

  builder.make_load(a_temp);
  builder.make_store(result);

  // set result's sign
  builder.make_load(sign_b);
  // if sign_b < 0 then result is negative
  builder.make_jneg(2);
  builder.make_jump(4);

  builder.make_load(zero);
  builder.make_sub(result);
  builder.make_store(result);

  builder.make_load(sign_b);
  builder.make_add(sign_a);
  builder.make_jzero(2);
  builder.make_jump(4);

  builder.make_load(b);
  builder.make_sub(result);
  builder.make_store(result);

  builder.make_load(result);
}

void block_to_vm(block *b, VM_builder &builder) {
  instr *i = b->head;

  VM_block *block =
      new VM_block(builder.get_number_of_blocks(), builder.get_size());
  builder.current_block = block->id;
  builder.add_block(block);
  if (i == nullptr) {
    return;
  }

  do {
    switch (i->kind) {
    case instr_kind::e_var: {
      instr_var *i_var = static_cast<instr_var *>(i);
      if (i_var->v_kind == variable_kind::e_single) {
        builder.make_cell(i_var->id);
        VM_var *v = new VM_var(i_var->id);
        // VM_var *v = new VM_var(c->id);
        builder.variables.push_back(v);
      } else {
        // if (dynamic_cast<instr_var_arr *>(i)) {
        //   instr_var_arr *i_var_arr = static_cast<instr_var_arr *>(i);
        //   builder.variables.reserve(i_var_arr->last - i_var_arr->first + 1);
        //   // for (int i = i_var_arr->first; i <= i_var_arr->last; ++i) {
        //   //   builder.make_cell(i_var_arr->id + i);
        //   //   VM_var *v = new VM_var(i_var_arr->id + i);
        //   //   builder.variables.push_back(v);
        //   // }
        // }
      }
      break;
    }
    case instr_kind::e_var_arg: {
      instr_var_arg *i_var = static_cast<instr_var_arg *>(i);
      var_args.push_back(i_var->id);
      builder.add_var_arg(i_var->id + CELL_OFFSET);
      indirect_ids.push_back(i_var->id + CELL_OFFSET);

      if (i_var->v_kind == variable_kind::e_single) {
        builder.make_cell(i_var->id);
        // VM_var *v = new VM_var(c->id);
        // variables.push_back(v);
      } else {
        if (dynamic_cast<instr_var_arr *>(i)) {
          instr_var_arr *i_var_arr = static_cast<instr_var_arr *>(i);
          for (int i = i_var_arr->first; i <= i_var_arr->last; ++i) {
            builder.make_cell(i_var_arr->id + i);
          }
        }
      }
      break;
    }
    case instr_kind::e_read: {
      instr_read *i_read = static_cast<instr_read *>(i);
      cell *address = builder.make_cell(i_read->address->id);
      if (VM_var *var = builder.get_var(i_read->address->id)) {
        var->initialize();
      }
      builder.make_get(address);
      break;
    }
    case instr_kind::e_main: {
      builder.was_main = true;
      builder.start_main = builder.get_size();
      break;
    }
    case instr_kind::e_for: {

      break;
    }
    case instr_kind::e_for_block: {

      break;
    }
    case instr_kind::e_write: {
      instr_write *i_write = static_cast<instr_write *>(i);
      cell *address = builder.make_cell(i_write->address->id);
      builder.make_put(address);
      break;
    }
    // probably wrong?
    case instr_kind::e_load: {
      instr_load *i_load = static_cast<instr_load *>(i);
      if (i_load->address->kind == instr_kind::e_half) {
        load_map[i_load->id] = -CELL_OFFSET;
        load_map[i_load->id] = -CELL_OFFSET;
        break;
      }

      if (VM_var *var = builder.get_var(i_load->address->id)) {
        if (i_load->mandatory_init && !var->init && !var->as_param) {
          std::cerr << "Error: variable not initialized\n";
          std::cerr << i_load->id << " - id\n";
          // exit(EXIT_FAILURE);
        }
      }
      load_map[i_load->id] = i_load->address->id;
      break;
    }
    case instr_kind::e_set_arg: {
      instr_set_arg *i_set_arg = static_cast<instr_set_arg *>(i);

      cell *arg = builder.make_cell(i_set_arg->arg->id);
      if (builder.was_main ||
          std::find(builder.var_args.begin(), builder.var_args.end(),
                    arg->id) == builder.var_args.end()) {
        builder.make_set(arg->id);
      } else {
        builder.make_lload(arg);
      }

      cell *param = builder.make_cell(i_set_arg->param->id);
      builder.make_sstore(param);
      indirect_ids.push_back(param->id);
      if (VM_var *real_arg = builder.get_var(i_set_arg->arg->id)) {
        real_arg->as_param = true;
      }
      break;
    }
    case instr_kind::e_const: {
      instr_const *i_const = static_cast<instr_const *>(i);
      builder.make_set(i_const->value);
      if (i_const->value == 0) {
        cell *c0 = builder.get_raw_cell(CELL_0);
        builder.make_store(c0);
        builder.consts.add_zero(i_const->id);
        load_map[i_const->id] = CELL_0;
      } else if (i_const->value == 1) {
        cell *c1 = builder.get_raw_cell(CELL_1);
        builder.make_store(c1);
        builder.consts.add_one(i_const->id);
        load_map[i_const->id] = CELL_1;
      } else if (i_const->value == -1) {
        cell *cneg1 = builder.get_raw_cell(CELL_NEG_1);
        builder.make_store(cneg1);
        builder.consts.add_neg_one(i_const->id);
        load_map[i_const->id] = CELL_NEG_1;
      } else {
        cell *c = builder.make_cell(i_const->id);
        if (i_const->need_store) {
          builder.make_store(c);
        }
      }
      break;
    }
    case instr_kind::e_store: {
      instr_store *i_store = static_cast<instr_store *>(i);
      if (i->prev->prev->kind != instr_kind::e_binary &&
          i->prev->kind != instr_kind::e_binary && i_store->need_load) {
        cell *value = builder.make_cell(load_map[i_store->value->id]);
        builder.make_load(value);
      }
      cell *address = builder.make_cell(i_store->address->id);
      if (std::find(indirect_ids.begin(), indirect_ids.end(), address->id) !=
          indirect_ids.end()) {
        builder.make_storei(address);
      } else {
        builder.make_store(address);
      }
      if (VM_var *var = builder.get_var(i_store->address->id)) {
        var->initialize();
      }
      break;
    }
    case instr_kind::e_half: {
      instr_half *i_half = static_cast<instr_half *>(i);
      if (i_half->arg) {
        cell *arg_cell = builder.make_cell(load_map[i_half->arg->id]);
        builder.make_load(arg_cell);
      }
      builder.make_half();
      builder.make_cell(i_half->id);
      break;
    }
    case instr_kind::e_binary: {
      instr_binary *i_binary = static_cast<instr_binary *>(i);
      switch (i_binary->b_kind) {
      case binary_kind::e_add: {
        if (i_binary->arg1) {
          cell *arg1_cell = builder.make_cell(load_map[i_binary->arg1->id]);
          builder.make_load(arg1_cell);
        }

        cell *arg2_cell = builder.make_cell(load_map[i_binary->arg2->id]);
        if (!i_binary->arg1) {
          arg2_cell = builder.make_cell(i_binary->arg2->id);
        }
        if (std::find(indirect_ids.begin(), indirect_ids.end(),
                      arg2_cell->id) != indirect_ids.end()) {
          builder.make_addi(arg2_cell);
        } else {
          builder.make_add(arg2_cell);
        }

        builder.make_cell(i_binary->id);
        break;
      }
      case binary_kind::e_sub: {
        cell *arg1_cell = builder.make_cell(load_map[i_binary->arg1->id]);
        builder.make_load(arg1_cell);

        cell *arg2_cell = builder.make_cell(load_map[i_binary->arg2->id]);
        if (std::find(indirect_ids.begin(), indirect_ids.end(),
                      arg2_cell->id) != indirect_ids.end()) {
          builder.make_subi(arg2_cell);
        } else {
          builder.make_sub(arg2_cell);
        }

        builder.make_cell(i_binary->id);
        break;
      }
      case binary_kind::e_mul: {
        generate_mul(builder, i_binary);
        break;
      }
      case binary_kind::e_div: {
        generate_div(builder, i_binary);
        break;
      }
      case binary_kind::e_mod: {
        generate_mod(builder, i_binary);
        break;
      }
      case binary_kind::e_not_bin: {
        // nothing to do - it won't happen
        break;
      }
      }
      break;
    }
    case instr_kind::e_cond: {
      instr_cond *i_cond = static_cast<instr_cond *>(i);
      switch (i_cond->cond_kind) {
      // arg1 = arg2 --> arg1 - arg2 = 0
      case condition_kind::e_eq: {
        builder.make_load(builder.make_cell(load_map[i_cond->arg1->id]));

        builder.make_sub(builder.make_cell(load_map[i_cond->arg2->id]));
        conditions[i_cond->id] = condition_kind::e_eq;
        break;
      }
      case condition_kind::e_neq: {
        builder.make_load(builder.make_cell(load_map[i_cond->arg1->id]));

        builder.make_sub(builder.make_cell(load_map[i_cond->arg2->id]));
        conditions[i_cond->id] = condition_kind::e_neq;
        break;
      }
      // arg1 <= arg2 --> !(arg1 - arg2 > 0)
      case condition_kind::e_leq: {
        cell *neg_one = builder.get_raw_cell(CELL_NEG_1);
        builder.make_load(neg_one);
        builder.make_store(builder.get_raw_cell(1));

        builder.make_load(builder.make_cell(load_map[i_cond->arg1->id]));
        builder.make_sub(builder.make_cell(load_map[i_cond->arg2->id]));

        builder.make_add(builder.get_raw_cell(1));
        conditions[i_cond->id] = condition_kind::e_leq;
        break;
      }
      // arg1 >= arg2 --> !(0 < arg2 - arg1)
      case condition_kind::e_geq: {
        cell *neg_one = builder.get_raw_cell(CELL_NEG_1);
        builder.make_load(neg_one);
        builder.make_store(builder.get_raw_cell(1));

        builder.make_load(builder.make_cell(load_map[i_cond->arg2->id]));
        builder.make_sub(builder.make_cell(load_map[i_cond->arg1->id]));

        builder.make_add(builder.get_raw_cell(1));
        conditions[i_cond->id] = condition_kind::e_geq;
        break;
      }
      // 0 < arg2 - arg1
      case condition_kind::e_le: {
        builder.make_load(builder.make_cell(load_map[i_cond->arg2->id]));
        builder.make_sub(builder.make_cell(load_map[i_cond->arg1->id]));

        conditions[i_cond->id] = condition_kind::e_le;
        break;
      }
      // arg1 - arg2 > 0
      case condition_kind::e_gr: {
        builder.make_load(builder.make_cell(load_map[i_cond->arg1->id]));
        builder.make_sub(builder.make_cell(load_map[i_cond->arg2->id]));

        conditions[i_cond->id] = condition_kind::e_gr;
        break;
      }
      case condition_kind::e_zero: {
        builder.make_load(builder.make_cell(load_map[i_cond->arg1->id]));
        conditions[i_cond->id] = condition_kind::e_zero;
        break;
      }
      }
      break;
    }
    case instr_kind::e_branch_c: {
      instr_branch_cond *i_branch_cond = (instr_branch_cond *)i;
      condition_kind kind = conditions[i_branch_cond->condition->id];
      switch (kind) {
      case condition_kind::e_eq: {
        VM_instr *jzero = builder.make_jzero(-builder.get_size());
        VM_jump *jjzero = (VM_jump *)jzero;
        builder.unset_jumps[jjzero] = i_branch_cond->true_target->id;
        VM_instr *j_not_zero = builder.make_jump(-builder.get_size());
        VM_jump *jj_not_zero = (VM_jump *)j_not_zero;
        builder.unset_jumps[jj_not_zero] = i_branch_cond->false_target->id;
        break;
      }
      case condition_kind::e_neq: {
        builder.make_jzero(2);

        VM_instr *jump = builder.make_jump(-builder.get_size());
        VM_jump *jjump = (VM_jump *)jump;
        builder.unset_jumps[jjump] = i_branch_cond->true_target->id;
        break;
      }
      case condition_kind::e_leq: {
        VM_instr *jneg = builder.make_jneg(-builder.get_size());
        VM_jump *jjneg = (VM_jump *)jneg;
        builder.unset_jumps[jjneg] = i_branch_cond->true_target->id;
        break;
      }
      case condition_kind::e_geq: {
        VM_instr *jneg = builder.make_jneg(-builder.get_size());
        VM_jump *jjneg = (VM_jump *)jneg;
        builder.unset_jumps[jjneg] = i_branch_cond->true_target->id;
        break;
      }
      case condition_kind::e_le: {
        VM_instr *jpos = builder.make_jpos(-builder.get_size());
        VM_jump *jjpos = (VM_jump *)jpos;
        builder.unset_jumps[jjpos] = i_branch_cond->true_target->id;
        break;
      }
      case condition_kind::e_gr: {
        VM_instr *jpos = builder.make_jpos(-builder.get_size());
        VM_jump *jjpos = (VM_jump *)jpos;
        builder.unset_jumps[jjpos] = i_branch_cond->true_target->id;
        break;
      }
      case condition_kind::e_zero: {
        VM_instr *jzero = builder.make_jpos(-builder.get_size());
        VM_jump *jjzero = (VM_jump *)jzero;
        builder.unset_jumps[jjzero] = i_branch_cond->false_target->id;
        // VM_instr *jzero = builder.make_jzero(-builder.get_size());
        // VM_jump *jjzero = (VM_jump *)jzero;
        // builder.unset_jumps[jjzero] = i_branch_cond->true_target->id;
        break;
      }
      }
      break;
    }
    case instr_kind::e_return: {
      instr_return *i_return = static_cast<instr_return *>(i);
      cell *ret_addr = builder.make_cell(i_return->fn_id);
      builder.make_rtrn(ret_addr);
      break;
    }
    case instr_kind::e_call: {
      instr_call *i_call = static_cast<instr_call *>(i);

      builder.make_set(builder.get_size() + 3);

      cell *ret_addr = builder.make_cell(i_call->fn->id);

      builder.make_store(ret_addr);
      int jump_to = -builder.get_size() +
                    builder.get_block_first_instr(i_call->fn_block->id);

      builder.make_jump(jump_to);
      break;
    }
    case instr_kind::e_branch_u: {
      instr_branch_uncond *i_branch_uncond =
          static_cast<instr_branch_uncond *>(i);

      if (i_branch_uncond->target->id < builder.get_number_of_blocks()) {
        int jump_to = -builder.get_size() + builder.get_block_first_instr(
                                                i_branch_uncond->target->id);
        builder.make_jump(jump_to);
      } else {
        int jump_to = -builder.get_size();
        VM_instr *jump = builder.make_jump(jump_to);
        VM_jump *jjump = (VM_jump *)jump;
        builder.unset_jumps[jjump] = i_branch_uncond->target->id;
      }
      break;
    }
    // don't know if it's working well
    case instr_kind::e_get_ptr: {
      instr_get_ptr *i_get_ptr = static_cast<instr_get_ptr *>(i);
      cell *cell_ptr = builder.make_cell(i_get_ptr->id);

      cell *array_cell = builder.make_cell(i_get_ptr->array->id);
      if (std::find(builder.var_args.begin(), builder.var_args.end(),
                    i_get_ptr->array->id + CELL_OFFSET) !=
          builder.var_args.end()) {

        builder.make_lload(array_cell);
      } else {
        builder.make_set(array_cell->id);
      }

      cell *offset_cell = builder.make_cell(load_map[i_get_ptr->offset->id]);
      builder.make_add(offset_cell);
      builder.make_store(cell_ptr);

      indirect_ids.push_back(cell_ptr->id);
      builder.add_var_arg(cell_ptr->id);
      break;
    }
    }
    i = i->next;
  } while (i != b->head);
}

// jump to main
void VM_builder::add_jump() {
  int consts = blocks[0]->instructions.size();
  if (start_main > consts) {
    if (blocks[1]->instructions[0]->kind == VM_instr_kind::vm_jump) {
      VM_jump *jump = (VM_jump *)blocks[1]->instructions[0];
      jump->target = start_main - consts;
    }
  }
}

// set targets for jumps
void VM_builder::update_jumps() {
  for (auto [instr, id] : unset_jumps) {
    instr->target += get_block_first_instr(id);
  }
}

void VM_builder::add_halt() { make_halt(); }

VM_instr *VM_builder::make_get(cell *address) {
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    cell *temp_cell = get_raw_cell(0);
    VM_get *i = new VM_get(get_size(), temp_cell);
    insert(i);
    VM_storei *storei = new VM_storei(get_size(), address);
    insert(storei);
    return i;
  } else {
    VM_get *i = new VM_get(get_size(), address);
    insert(i);
    return i;
  }
}

VM_instr *VM_builder::make_put(cell *address) {
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    cell *temp_cell = get_raw_cell(2);
    VM_loadi *loadi = new VM_loadi(get_size(), address);
    insert(loadi);
    VM_store *store = new VM_store(get_size(), temp_cell);
    insert(store);
    VM_put *i = new VM_put(get_size(), temp_cell);
    insert(i);
    return i;
  } else {
    VM_put *i = new VM_put(get_size(), address);
    insert(i);
    return i;
  }
}

VM_instr *VM_builder::make_load(cell *address) {
  if (address->id == 0) {
    return nullptr;
  }
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    VM_loadi *i = new VM_loadi(get_size(), address);
    insert(i);
    return i;
  } else {
    VM_load *i = new VM_load(get_size(), address);
    insert(i);
    return i;
  }
}

VM_instr *VM_builder::make_lload(cell *address) {
  VM_load *i = new VM_load(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_store(cell *address) {
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    VM_storei *i = new VM_storei(get_size(), address);
    insert(i);
    return i;
  } else {
    VM_store *i = new VM_store(get_size(), address);
    insert(i);
    return i;
  }
}
VM_instr *VM_builder::make_sstore(cell *address) {
  VM_store *i = new VM_store(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_loadi(cell *address) {
  VM_loadi *i = new VM_loadi(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_storei(cell *address) {
  VM_storei *i = new VM_storei(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_add(cell *address) {
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    VM_addi *i = new VM_addi(get_size(), address);
    insert(i);
    return i;
  } else {
    VM_add *i = new VM_add(get_size(), address);
    insert(i);
    return i;
  }
}

VM_instr *VM_builder::make_sub(cell *address) {
  if (std::find(var_args.begin(), var_args.end(), address->id) !=
      var_args.end()) {
    VM_subi *i = new VM_subi(get_size(), address);
    insert(i);
    return i;
  } else {
    VM_sub *i = new VM_sub(get_size(), address);
    insert(i);
    return i;
  }
}
VM_instr *VM_builder::make_addi(cell *address) {
  VM_addi *i = new VM_addi(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_subi(cell *address) {
  VM_subi *i = new VM_subi(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_set(long long value) {
  VM_set *i = new VM_set(get_size(), value);
  // if (value == 0) {
  //   if (is_zero) {
  //     return i;
  //   }
  //   is_zero = true;
  // }
  // if (value == 1) {
  //   if (is_one) {
  //     return i;
  //   }
  //   is_one = true;
  // }
  // if (value == -1) {
  //   if (is_neg_one) {
  //     return i;
  //   }
  //   is_neg_one = true;
  // }
  insert(i);
  return i;
}

VM_instr *VM_builder::make_half() {
  VM_half *i = new VM_half(get_size());
  insert(i);
  return i;
}

VM_instr *VM_builder::make_jump(int value) {
  VM_jump *i = new VM_jump(get_size(), value);
  if (value != 1) {
    insert(i);
  }
  return i;
}

VM_instr *VM_builder::make_jpos(int value) {
  VM_jpos *i = new VM_jpos(get_size(), value);
  if (value != 1) {
    insert(i);
  }
  return i;
}

VM_instr *VM_builder::make_jzero(int value) {
  VM_jzero *i = new VM_jzero(get_size(), value);
  if (value != 1) {
    insert(i);
  }
  return i;
}

VM_instr *VM_builder::make_jneg(int value) {
  VM_jneg *i = new VM_jneg(get_size(), value);
  if (value != 1) {
    insert(i);
  }
  return i;
}

VM_instr *VM_builder::make_rtrn(cell *address) {
  VM_rtrn *i = new VM_rtrn(get_size(), address);
  insert(i);
  return i;
}

VM_instr *VM_builder::make_halt() {
  VM_halt *i = new VM_halt(get_size());
  insert(i);
  return i;
}
