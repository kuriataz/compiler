#include "matches.hpp"
#include "blocks.hpp"
#include "commands.hpp"
#include "instructions.hpp"
#include "ir.hpp"
#include "ir_to_vm.hpp"
#include "print_vm.hpp"
#include "types.hpp"
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdio.h>
#include <string>
#include <unordered_map>
#include <vector>

static std::string output_file;
void set_output_file(std::string file) { output_file = file; }

bool opt_binary = true;
bool opt_uses = true;
bool opt_fns = true;
bool opt_cnts = true;
bool opt_for = true;

void set_optimization(bool binary, bool uses, bool fns, bool cnts, bool o_for) {
  opt_binary = binary;
  opt_uses = uses;
  opt_fns = fns;
  opt_cnts = cnts;
  opt_for = o_for;
}
// static FILE *output_file = nullptr;
// void set_output_file(FILE *file) { output_file = file; }

// static std::unordered_map<std::size_t, instr *> builder.instr_map;
static std::unordered_map<std::size_t, function *> fn_map;
static builder builder;
static VM_builder vm_builder;

instr *get_from_map(long long value) {
  std::size_t hash_key = std::hash<long long>{}(value);
  return builder.instr_map[hash_key];
}
instr *get_from_map(std::string value) {
  std::size_t hash_key = std::hash<std::string>{}(value);
  return builder.instr_map[hash_key];
}
function *get_fn_from_map(std::string value) {
  std::size_t hash_key = std::hash<std::string>{}(value);
  return fn_map[hash_key];
}

void clear_maps() {
  for (auto &[key, value] : builder.instr_map) {
    delete value;
  }
  builder.instr_map.clear();

  for (auto &[key, value] : fn_map) {
    delete value;
  }
  fn_map.clear();
}

void handle_commands(std::vector<command *> *commands, block **block,
                     std::string forbidden_fn, int fn_id, val *iter_val) {
  for (auto com : *commands) {
    switch (com->kind) {
    case command_kind::c_assign: {
      command_assign *copy = (command_assign *)com;
      if (iter_val != nullptr &&
          (std::strcmp(copy->identifier->name, iter_val->name.c_str()) == 0)) {
        std::cerr << "Error: iterator reassignment\n";
        exit(EXIT_FAILURE);
      }
      match_assignment(copy->identifier, copy->e, *block);
      break;
    }
    case command_kind::c_write: {
      command_write *copy = (command_write *)com;
      match_write(copy->value, *block);
      break;
    }
    case command_kind::c_read: {
      command_read *copy = (command_read *)com;
      match_read(copy->identifier, *block);
      break;
    }
    case command_kind::c_call: {
      command_call *copy = (command_call *)com;
      if (copy->identifier == forbidden_fn) {
        std::cerr << "Error: recursive call\n";
        exit(EXIT_FAILURE);
        break;
      }
      match_func_call(copy->identifier, &copy->args, *block);
      break;
    }
    case command_kind::c_if: {
      command_if *copy = (command_if *)com;
      *block = match_if(copy->condition, copy->commands, *block);
      break;
    }
    case command_kind::c_if_else: {
      command_if_else *copy = (command_if_else *)com;
      *block = match_if_else(copy->condition, copy->true_commands,
                             copy->false_commands, *block);
      break;
    }
    case command_kind::c_while: {
      command_while *copy = (command_while *)com;
      *block = match_while(copy->condition, copy->commands, *block);
      break;
    }
    case command_kind::c_repeat: {
      command_repeat *copy = (command_repeat *)com;
      *block = match_repeat(copy->condition, copy->commands, *block);
      break;
    }
    case command_kind::c_for: {
      command_for *copy = (command_for *)com;
      *block = match_for(copy->identifier, copy->from, copy->to, copy->commands,
                         *block, false);
      break;
    }
    case command_kind::c_for_down: {
      command_for *copy = (command_for *)com;
      *block = match_for(copy->identifier, copy->from, copy->to, copy->commands,
                         *block, true);
      break;
    }
    default:
      break;
    }
  }
  if (fn_id != -1) {
    instr *rtrn = make_return(builder.instr_counter++, fn_id);
    builder.append_to_block(*block, rtrn);
  }
}

char *num2string(long long num) {
  std::string s = std::to_string(num);
  return strdup(s.c_str());
}

void match_main(std::vector<command *> *commands,
                std::vector<decl *> *declarations) {
  block *main_block = builder.get_new_block();
  main_block->is_main = true;
  instr_main *main = new instr_main(builder.instr_counter++);
  builder.append_to_block(main_block, main);
  for (auto decl : *declarations) {
    match_declaration(decl, main_block);
  }

  handle_commands(commands, &main_block);

  if (opt_fns) {
    builder.opt_fns();
  }
  if (opt_cnts) {
    // builder.var_to_const();
    builder.opt_const();
  }
  if (opt_binary) {
    builder.opt_bin();
  }
  if (opt_for) {
    builder.unroll_for();
  }
  if (opt_uses) {
    // builder.store_load_mask();
    builder.optimize();
  }
  builder.print();
  builder.to_vm(vm_builder);
  print_to_vm(vm_builder.blocks, output_file);
  print_to_vm(vm_builder.blocks);
  // print_to_vm(vm_builder.blocks, "out.txt");
  clear_maps();
}

void match_binary(std::string p, val *left, val *right, enum binary_kind kind,
                  block *block) {
  instr *a1 = get_from_map(left->name);
  instr *load_a1 = nullptr;
  instr *a2 = get_from_map(right->name);
  instr *load_a2 = nullptr;

  if (dynamic_cast<instr_var_arr *>(a1)) {
    match_get_ptr(left->identifier, block, &a1);
    load_a1 = make_load(builder.instr_counter++, a1, true);
    builder.map_load(load_a1->id, a1);
    builder.append_to_block(block, load_a1);
  } else if (dynamic_cast<instr_var_arg *>(a1)) {
    instr_var_arg *aa1 = static_cast<instr_var_arg *>(a1);
    if (aa1->v_kind == variable_kind::e_array) {
      match_get_ptr(left->identifier, block, &a1);
      load_a1 = make_load(builder.instr_counter++, a1, true);
      builder.map_load(load_a1->id, a1);
      builder.append_to_block(block, load_a1);
    } else {
      load_a1 = make_load(builder.instr_counter++, a1, true);
      builder.map_load(load_a1->id, a1);
      builder.append_to_block(block, load_a1);
    }
  } else {
    load_a1 = make_load(builder.instr_counter++, a1, true);
    builder.map_load(load_a1->id, a1);
    builder.append_to_block(block, load_a1);
  }
  if (dynamic_cast<instr_var_arr *>(a2)) {
    match_get_ptr(right->identifier, block, &a2);
    load_a2 = make_load(builder.instr_counter++, a2, true);
    builder.map_load(load_a2->id, a2);
    builder.append_to_block(block, load_a2);
  } else if (dynamic_cast<instr_var_arg *>(a2)) {
    instr_var_arg *aa2 = static_cast<instr_var_arg *>(a2);
    if (aa2->v_kind == variable_kind::e_array) {
      match_get_ptr(right->identifier, block, &a2);
      load_a2 = make_load(builder.instr_counter++, a2, true);
      builder.map_load(load_a2->id, a2);
      builder.append_to_block(block, load_a2);
    } else {
      load_a2 = make_load(builder.instr_counter++, a2, true);
      builder.map_load(load_a2->id, a2);
      builder.append_to_block(block, load_a2);
    }
  } else {
    load_a2 = make_load(builder.instr_counter++, a2, true);
    builder.map_load(load_a2->id, a2);
    builder.append_to_block(block, load_a2);
  }

  instr *new_instr =
      make_binary(kind, builder.instr_counter++, load_a1, load_a2);
  builder.append_to_block(block, new_instr);
  std::size_t hash_key = std::hash<std::string>{}(p);
  builder.instr_map[hash_key] = new_instr;
}

void match_condition(cond *condition, block *block) {

  instr *a1 = get_from_map(condition->value1->name);
  if (dynamic_cast<instr_var_arr *>(a1)) {
    match_get_ptr(condition->value1->identifier, block, &a1);
  }
  if (dynamic_cast<instr_var_arg *>(a1)) {
    instr_var_arg *aa1 = static_cast<instr_var_arg *>(a1);
    if (aa1->v_kind == variable_kind::e_array) {
      match_get_ptr(condition->value1->identifier, block, &a1);
    }
  }
  instr *load_a1 = make_load(builder.instr_counter++, a1, true);
  builder.map_load(load_a1->id, a1);
  instr *a2 = get_from_map(condition->value2->name);
  if (dynamic_cast<instr_var_arr *>(a2)) {
    match_get_ptr(condition->value2->identifier, block, &a2);
  }
  if (dynamic_cast<instr_var_arg *>(a2)) {
    instr_var_arg *aa2 = static_cast<instr_var_arg *>(a2);
    if (aa2->v_kind == variable_kind::e_array) {
      match_get_ptr(condition->value2->identifier, block, &a2);
    }
  }
  instr *load_a2 = make_load(builder.instr_counter++, a2, true);
  builder.map_load(load_a2->id, a2);
  instr *new_instr = make_cond(condition->cond_kind, builder.instr_counter++,
                               load_a1, load_a2);
  std::size_t hash_key = std::hash<std::string>{}(condition->string_id);
  builder.instr_map[hash_key] = new_instr;
  builder.append_to_block(block, load_a1);
  builder.append_to_block(block, load_a2);
  builder.append_to_block(block, new_instr);
}

void match_get_ptr(iden *identifier, block *block, instr **address) {
  if (identifier->from_num) {
    match_const(std::stoi(identifier->position), block);
  }

  instr *pos_addr = get_from_map(identifier->position);
  instr *load_pos = make_load(builder.instr_counter++, pos_addr, true);

  builder.append_to_block(block, load_pos);

  if (dynamic_cast<instr_var_arg *>(*address)) {
    instr_var_arg *aa = static_cast<instr_var_arg *>(*address);
    if (aa->v_kind == variable_kind::e_single) {
      std::cerr << "Error: wrong arg_variable usage\n";
      exit(EXIT_FAILURE);
    }
  } else if (!dynamic_cast<instr_var_arr *>(*address)) {
    std::cerr << "Error: wrong variable usage\n";
    exit(EXIT_FAILURE);
  }

  *address = make_get_ptr(builder.instr_counter++, *address, load_pos,
                          identifier->start_idx);
  builder.append_to_block(block, *address);
}

void match_assignment(iden *identifier, expr *e, block *block) {
  instr *address = get_from_map(identifier->name);
  address->set_value = false;

  if (identifier->iden_kind == identifier_kind::e_array) {
    match_get_ptr(identifier, block, &address);
  }
  if (e->bin_kind != binary_kind::e_not_bin) {
    if (e->value1->v_kind == val_kind::e_number) {
      match_const(std::stoll(e->value1->name), block);
    }
    if (e->value2->v_kind == val_kind::e_number) {
      match_const(std::stoll(e->value2->name), block);
    }
    match_binary(e->value->name, e->value1, e->value2, e->bin_kind, block);
  } else if (e->value->v_kind == val_kind::e_number) {
    match_const(std::stoll(e->value->name), block);
    address->value = std::stoll(e->value->name);
    address->set_value = true;
  } else if (e->value->v_kind == val_kind::e_identifier) {
    if (e->value->identifier->iden_kind == identifier_kind::e_array) {
      instr *addr = get_from_map(e->value->identifier->name);
      match_get_ptr(e->value->identifier, block, &addr);

      instr *load = make_load(builder.instr_counter++, addr, true);
      builder.map_load(load->id, addr);
      builder.append_to_block(block, load);

      instr *store = make_store(builder.instr_counter++, address, load);
      builder.append_to_block(block, store);

      return;
    }
  }
  instr *value = get_from_map(e->value->name);
  instr *load = make_load(builder.instr_counter++, value, true);
  builder.map_load(load->id, value);
  builder.append_to_block(block, load);

  instr *store = make_store(builder.instr_counter++, address, load);
  builder.append_to_block(block, store);
}

void match_declaration(decl *d, block *block) {
  if (d->decl_kind == declaration_kind::e_single) {
    instr_var *var = make_var(builder.instr_counter++, d->identifier);
    std::size_t hash_key = std::hash<std::string>{}(d->identifier->name);
    builder.instr_map[hash_key] = var;
    builder.append_to_block(block, var);
  } else {
    instr_var_arr *var = make_var_arr(builder.instr_counter++ - d->first,
                                      d->identifier, d->first, d->last);
    builder.instr_counter += d->size + 1; // allocate memory??
    std::size_t hash_key = std::hash<std::string>{}(d->identifier->name);
    builder.instr_map[hash_key] = var;
    builder.append_to_block(block, var);
  }
}

void match_arg(argument *arg, block *block) {
  iden *i = new iden(arg->name.data());
  instr_var_arg *var = make_var_arg(builder.instr_counter++, i);
  if (arg->arg_kind == argument_kind::e_array) {
    var->v_kind = variable_kind::e_array;
  }
  std::size_t hash_key = std::hash<std::string>{}(arg->name);
  builder.instr_map[hash_key] = var;
  builder.append_to_block(block, var);
}

void match_const(long long number, block *b) {
  if (std::find(builder.matched_consts.begin(), builder.matched_consts.end(),
                number) != builder.matched_consts.end()) {
    return;
  }
  instr_const *constant = make_const(builder.instr_counter++, number);
  std::string c = std::to_string(number);
  std::size_t hash_key = std::hash<std::string>{}(c);
  if (builder.instr_map[hash_key] == constant) {
    std::cout << "const already exists\n";
    return;
  }
  builder.instr_map[hash_key] = constant;

  block *c_block = builder.constants_block;
  builder.append_to_block(c_block, constant);
  // builder.append_to_block(b, constant);

  builder.matched_consts.push_back(number);
}

void match_read(iden *identifier, block *block) {
  if (identifier->iden_kind == identifier_kind::e_array) {
  }
  instr *address = get_from_map(identifier->name);
  if (identifier->iden_kind == identifier_kind::e_array) {
    match_get_ptr(identifier, block, &address);
  }
  instr_read *read = make_read(builder.instr_counter++, address);
  builder.append_to_block(block, read);
}

void match_write(val *value, block *block) {
  if (value->v_kind == val_kind::e_number) {
    match_const(std::stoll(value->name), block);
  }
  instr *address = get_from_map(value->name);
  if ((value->v_kind == val_kind::e_identifier) &&
      (value->identifier->iden_kind == identifier_kind::e_array)) {
    match_get_ptr(value->identifier, block, &address);
  }
  instr_write *write = make_write(builder.instr_counter++, address);
  builder.append_to_block(block, write);
}

void match_func_head(char *identifier, std::vector<argument *> *args) {

  function *fn = make_function(identifier, builder.instr_counter++);
  block *fn_block = builder.get_new_block();
  fn->set_entry_block(fn_block);
  for (auto arg : *args) {
    match_arg(arg, fn_block);
  }
  int i = 0;
  for (auto arg : *args) {
    if (arg->arg_kind == argument_kind::e_array) {
      fn->add_array_param(i);
    }
    instr *arg_instr = get_from_map(arg->name);
    fn->add_param((instr_var_arg *)arg_instr);
    ++i;
  }

  std::size_t hash_key = std::hash<std::string>{}(identifier);
  fn_map[hash_key] = fn;
}

void match_function(const char *identifier, std::vector<command *> *commands,
                    std::vector<decl *> *declarations) {
  function *fn = get_fn_from_map(identifier);
  block *fn_block = fn->entry_block;
  if (declarations != nullptr) {
    for (auto decl : *declarations) {
      match_declaration(decl, fn_block);
    }

    for (auto decl : *declarations) {
      instr *local = get_from_map(decl->identifier->name);
      fn->add_local((instr_var *)local);
    }
  }
  if (fn->check_vars() == false) {
    std::cerr << "Error: variable name conflict\n";
    exit(EXIT_FAILURE);
  }
  handle_commands(commands, &fn_block, identifier, fn->id);
  fn_block->is_rtrn = true;
}

void match_func_call(std::string identifier, std::vector<char *> *args,
                     block *entry_block) {

  function *fn = get_fn_from_map(identifier);
  if (fn == nullptr) {
    std::cerr << "Error: function not found\n";
    exit(EXIT_FAILURE);
  }
  std::vector<instr_var_arg *> args_instr;
  int i = 0;
  std::vector<int> array_args_ids;
  for (auto arg : *args) {
    instr *arg_instr = get_from_map(arg);
    args_instr.push_back((instr_var_arg *)arg_instr);

    if (dynamic_cast<instr_var_arr *>(arg_instr)) {
      array_args_ids.push_back(i);
    }
    ++i;
  }
  if (fn->params.size() != args_instr.size()) {
    std::cerr << "Error: wrong parameters\n";
    exit(EXIT_FAILURE);
  }
  if (array_args_ids != fn->array_params) {
    std::cerr << "Error: wrong array parameters\n";
    exit(EXIT_FAILURE);
  }
  for (size_t i = 0; i < args_instr.size(); ++i) {
    instr *set_arg = new instr_set_arg(builder.instr_counter++, fn->params[i],
                                       args_instr[i]);
    builder.append_to_block(entry_block, set_arg);
  }

  instr *call_fn = new instr_call(builder.instr_counter++, fn->entry_block, fn);
  builder.append_to_block(entry_block, call_fn);
  builder.add_call(fn->entry_block);
}

block *match_if(cond *condition, std::vector<command *> *commands,
                block *entry_block) {
  block *entry = builder.get_new_block();
  instr_branch_uncond *to_entry_branch =
      new instr_branch_uncond(builder.instr_counter++, entry);
  builder.append_to_block(entry_block, to_entry_branch);

  if (condition->value1->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value1->name), entry);
  }
  if (condition->value2->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value2->name), entry);
  }

  match_condition(condition, entry);

  block *false_block = builder.get_new_block();

  block *true_block = builder.get_new_block();
  block *first_true_block = true_block;
  handle_commands(commands, &true_block);

  instr *cond_instr = get_from_map(condition->string_id);

  instr_cond *ccond_instr = (instr_cond *)cond_instr;

  instr_branch_cond *cond_branch = new instr_branch_cond(
      builder.instr_counter++, ccond_instr, first_true_block, false_block);
  builder.append_to_block(entry, cond_branch);

  block *converge_block = builder.get_new_block();
  instr_branch_uncond *converge_branch_t =
      new instr_branch_uncond{builder.instr_counter++, converge_block};
  instr_branch_uncond *converge_branch_f =
      new instr_branch_uncond{builder.instr_counter++, converge_block};

  builder.append_to_block(true_block, converge_branch_t);
  builder.append_to_block(false_block, converge_branch_f);

  return converge_block;
}

block *match_if_else(cond *condition, std::vector<command *> *true_commands,
                     std::vector<command *> *false_commands,
                     block *entry_block) {

  block *entry = builder.get_new_block();
  instr_branch_uncond *to_entry_branch =
      new instr_branch_uncond(builder.instr_counter++, entry);
  builder.append_to_block(entry_block, to_entry_branch);

  if (condition->value1->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value1->name), entry);
  }
  if (condition->value2->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value2->name), entry);
  }

  match_condition(condition, entry);

  block *false_block = builder.get_new_block();
  block *first_false_block = false_block;
  handle_commands(false_commands, &false_block);

  block *true_block = builder.get_new_block();
  block *first_true_block = true_block;
  handle_commands(true_commands, &true_block);

  instr *cond_instr = get_from_map(condition->string_id);

  instr_cond *ccond_instr = (instr_cond *)cond_instr;

  instr_branch_cond *cond_branch =
      new instr_branch_cond(builder.instr_counter++, ccond_instr,
                            first_true_block, first_false_block);
  builder.append_to_block(entry, cond_branch);

  block *converge_block = builder.get_new_block();

  instr_branch_uncond *converge_branch_t =
      new instr_branch_uncond{builder.instr_counter++, converge_block};
  instr_branch_uncond *converge_branch_f =
      new instr_branch_uncond{builder.instr_counter++, converge_block};

  builder.append_to_block(true_block, converge_branch_t);
  builder.append_to_block(false_block, converge_branch_f);

  return converge_block;
}

block *match_repeat(cond *condition, std::vector<command *> *commands,
                    block *entry_block) {

  block *body_block = builder.get_new_block();
  block *header_block = builder.get_new_block();

  if (condition->value1->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value1->name), header_block);
  }
  if (condition->value2->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value2->name), header_block);
  }

  match_condition(condition, header_block);

  // instr_branch_uncond *to_header_branch =
  //     new instr_branch_uncond(builder.instr_counter++, header_block);

  block *first_body_block = body_block;
  handle_commands(commands, &body_block);

  instr_branch_uncond *to_body_branch =
      new instr_branch_uncond(builder.instr_counter++, first_body_block);
  builder.append_to_block(entry_block, to_body_branch);

  block *converge_block = builder.get_new_block();

  instr *cond_instr = get_from_map(condition->string_id);
  instr_cond *ccond_instr = (instr_cond *)cond_instr;

  instr_branch_cond *cond_branch = new instr_branch_cond(
      builder.instr_counter++, ccond_instr, converge_block,
      first_body_block); // if condition is true go to converge

  builder.append_to_block(header_block, cond_branch);

  instr_branch_uncond *back_to_header =
      new instr_branch_uncond(builder.instr_counter++, header_block);

  builder.append_to_block(body_block, back_to_header);

  return converge_block;
}

block *match_while(cond *condition, std::vector<command *> *commands,
                   block *entry_block) {

  block *header_block = builder.get_new_block();

  if (condition->value1->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value1->name), header_block);
  }
  if (condition->value2->v_kind == val_kind::e_number) {
    match_const(std::stoll(condition->value2->name), header_block);
  }

  match_condition(condition, header_block);

  instr_branch_uncond *to_header_branch =
      new instr_branch_uncond(builder.instr_counter++, header_block);

  builder.append_to_block(entry_block, to_header_branch);

  block *false_block = builder.get_new_block();

  block *true_block = builder.get_new_block();
  block *first_true_block = true_block;
  handle_commands(commands, &true_block);

  block *converge_block = builder.get_new_block();

  instr *cond_instr = get_from_map(condition->string_id);
  instr_cond *ccond_instr = (instr_cond *)cond_instr;

  instr_branch_cond *cond_branch = new instr_branch_cond(
      builder.instr_counter++, ccond_instr, first_true_block, false_block);
  builder.append_to_block(header_block, cond_branch);

  instr_branch_uncond *back_to_header =
      new instr_branch_uncond(builder.instr_counter++, header_block);

  builder.append_to_block(true_block, back_to_header);

  instr_branch_uncond *converge_branch_f =
      new instr_branch_uncond{builder.instr_counter++, converge_block};

  builder.append_to_block(false_block, converge_branch_f);

  return converge_block;
}

block *match_for(iden *identifier, val *from, val *to,
                 std::vector<command *> *commands, block *entry_block,
                 bool down) {

  block *header_block = builder.get_new_block();
  instr_for *for_label =
      new instr_for(builder.instr_counter++, identifier->name, true);
  builder.append_to_block(header_block, for_label);

  val *iter_val = new val(val_kind::e_identifier, identifier);
  instr *iter = make_var(builder.instr_counter++, identifier);
  std::size_t hash_key = std::hash<std::string>{}(identifier->name);
  builder.instr_map[hash_key] = iter;
  builder.append_to_block(header_block, iter);

  iden *to_iden = new iden(strdup(
      (to->name + "for" + std::to_string(builder.instr_counter++)).c_str()));

  instr *to_for_instr = make_var(builder.instr_counter++, to_iden);
  std::size_t hash_key2 = std::hash<std::string>{}(to_iden->name);
  builder.instr_map[hash_key2] = to_for_instr;
  builder.append_to_block(header_block, to_for_instr);

  expr *e = new expr(0, to);
  match_assignment(to_iden, e, header_block);

  if (from->v_kind == val_kind::e_number) {
    match_const(std::stoll(from->name), header_block);
  }
  if (to->v_kind == val_kind::e_number) {
    match_const(std::stoll(to->name), header_block);
  }

  instr_branch_uncond *to_header_branch =
      new instr_branch_uncond(builder.instr_counter++, header_block);

  builder.append_to_block(entry_block, to_header_branch);

  // iter = from
  instr *val_from = get_from_map(from->name);
  if (dynamic_cast<instr_var_arr *>(val_from)) {
    match_get_ptr(from->identifier, header_block, &val_from);
  } else if (dynamic_cast<instr_var_arg *>(val_from)) {
    instr_var_arg *aa1 = static_cast<instr_var_arg *>(val_from);
    if (aa1->v_kind == variable_kind::e_array) {
      match_get_ptr(from->identifier, header_block, &val_from);
    }
  }
  instr *load_from = make_load(builder.instr_counter++, val_from, true);
  builder.append_to_block(header_block, load_from);
  instr *store_from = make_store(builder.instr_counter++, iter, load_from);
  builder.append_to_block(header_block, store_from);

  block *true_block = builder.get_new_block();
  block *first_true_block = true_block;

  instr_for_block *start_for =
      new instr_for_block(builder.instr_counter++, identifier->name, true);
  builder.append_to_block(true_block, start_for);

  handle_commands(commands, &true_block, "", -1, iter_val);

  instr_for_block *end_for =
      new instr_for_block(builder.instr_counter++, identifier->name, false);
  builder.append_to_block(true_block, end_for);

  block *update_block = builder.get_new_block();

  instr_branch_uncond *to_update_branch =
      new instr_branch_uncond(builder.instr_counter++, update_block);
  builder.append_to_block(true_block, to_update_branch);

  match_const(1, update_block); // increment
  if (down) {
    match_binary(std::string(identifier->name) + "," + std::to_string(1),
                 iter_val, new val(val_kind::e_number, 1), binary_kind::e_sub,
                 update_block);
  } else {
    match_binary(std::string(identifier->name) + "," + std::to_string(1),
                 iter_val, new val(val_kind::e_number, 1), binary_kind::e_add,
                 update_block);
  }
  instr *result =
      get_from_map(std::string(identifier->name) + "," + std::to_string(1));
  instr *load_result = make_load(builder.instr_counter++, result);
  builder.append_to_block(update_block, load_result);

  instr *store = make_store(builder.instr_counter++, iter, load_result);
  builder.append_to_block(update_block, store);

  block *check_block = builder.get_new_block();

  instr_branch_uncond *to_check_branch =
      new instr_branch_uncond(builder.instr_counter++, check_block);

  builder.append_to_block(header_block, to_check_branch);

  instr_branch_uncond *to_check_branch2 =
      new instr_branch_uncond(builder.instr_counter++, check_block);

  builder.append_to_block(update_block, to_check_branch2);

  instr *load_iter = make_load(builder.instr_counter++, iter);
  builder.append_to_block(check_block, load_iter);

  instr *val_to = get_from_map(to_iden->name);
  if (dynamic_cast<instr_var_arr *>(val_to)) {
    match_get_ptr(to_iden, check_block, &val_to);
  } else if (dynamic_cast<instr_var_arg *>(val_to)) {
    instr_var_arg *aa1 = static_cast<instr_var_arg *>(val_to);
    if (aa1->v_kind == variable_kind::e_array) {
      match_get_ptr(to_iden, check_block, &val_to);
    }
  }

  instr *load_to = make_load(builder.instr_counter++, val_to, true);
  builder.append_to_block(check_block, load_to);

  instr_cond *cond_instr = new instr_cond(
      condition_kind::e_leq, builder.instr_counter++, load_iter, load_to);
  if (down) {
    cond_instr->cond_kind = condition_kind::e_geq;
    for_label->down = true;
  }
  builder.append_to_block(check_block, cond_instr);

  block *converge_block = builder.get_new_block();

  instr_branch_cond *cond_branch = new instr_branch_cond(
      builder.instr_counter++, cond_instr, first_true_block, converge_block);

  builder.append_to_block(check_block, cond_branch);

  instr_for *end_for_label =
      new instr_for(builder.instr_counter++, identifier->name, false);
  builder.append_to_block(check_block, end_for_label);

  return converge_block;
}
