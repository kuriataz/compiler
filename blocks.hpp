#pragma once

#include "instructions.hpp"
#include "ir.hpp"
#include "ir_to_vm.hpp"
#include <algorithm>
#include <unordered_map>
#include <vector>

struct instr_branch_cond : public instr {
  instr *condition;
  block *true_target;
  block *false_target;

  instr_branch_cond(int id, instr_cond *condition, block *true_target,
                    block *false_target)
      : instr(instr_kind::e_branch_c, id), condition(condition),
        true_target(true_target), false_target(false_target) {
    condition->uses.push_back(this);
    this->uses.push_back(this);
  }
};

struct instr_branch_uncond : public instr {
  block *target;

  instr_branch_uncond(int id, block *target)
      : instr(instr_kind::e_branch_u, id), target(target) {
    this->uses.push_back(this);
  }
};

struct builder {
  int instr_counter = 1;
  int counter_blocks = 0;
  std::vector<block *> blocks;
  block *current_block;
  std::vector<long long> matched_consts;
  std::map<int, instr *> load_map;
  std::unordered_map<std::size_t, instr *> instr_map;
  std::vector<block *> called_fns;
  block *constants_block;

  builder() : current_block(nullptr) {
    constants_block = get_new_block();
    instr_const *zero = make_const(instr_counter++, 0);
    zero->uses.push_back(zero);
    std::string c = std::to_string(0);
    std::size_t hash_key = std::hash<std::string>{}(c);
    instr_map[hash_key] = zero;
    append_to_block(constants_block, zero);

    instr_const *one = make_const(instr_counter++, 1);
    one->uses.push_back(one);
    c = std::to_string(1);
    hash_key = std::hash<std::string>{}(c);
    instr_map[hash_key] = one;
    append_to_block(constants_block, one);

    instr_const *neg_one = make_const(instr_counter++, -1);
    neg_one->uses.push_back(neg_one);
    c = std::to_string(-1);
    hash_key = std::hash<std::string>{}(c);
    instr_map[hash_key] = neg_one;
    append_to_block(constants_block, neg_one);

    matched_consts.push_back(0);
    matched_consts.push_back(1);
    matched_consts.push_back(-1);
  }

  int get_number_of_blocks() { return blocks.size(); }

  void print() {
    std::cout << "number of blocks: " << blocks.size()
              << ", should be: " << counter_blocks << "\n";
    for (auto block : blocks) {
      block->print();
    }
  }

  void remove_uses(instr *i);
  void replace_uses(instr *old_instr, instr *new_instr);

  void set_for_data(for_data &f_data);

  void opt_fns();
  void opt_binary();
  void opt_bin();
  void store_load_mask();
  void replace_load(int start_block, instr *current, instr *value,
                    instr_store *store);
  void var_to_const();
  void unroll_for();
  for_data set_unroll_for();
  void opt_const();
  void opt_cnst();
  bool opt_uses();
  void optimize();

  void map_load(int id, instr *i) { load_map[id] = i; }

  void add_call(block *fn_block) { called_fns.push_back(fn_block); }

  void append(instr *i) {
    if (current_block == nullptr) { // it should happen only once
      block *b = new block(counter_blocks++, i);
      set_current(b);
    }

    current_block->append(i);
  }

  void append_to_block(block *b, instr *i) {
    if (b == nullptr) { // it should happen only once
      std::cout << "nullptr.\n";
    }
    if (blocks.end() == std::find(blocks.begin(), blocks.end(), b)) {
      blocks.push_back(b);
    }
    b->append(i);
  }

  block *get_new_block(instr *i) {
    block *new_block = new block(counter_blocks++, i);
    blocks.push_back(new_block);
    return new_block;
  }
  block *get_new_block() {
    block *new_block = new block(counter_blocks++);
    blocks.push_back(new_block);
    return new_block;
  }

  void set_current(block *b) {
    if (b == nullptr) {
      return;
    }
    if (blocks.end() == std::find(blocks.begin(), blocks.end(), b)) {
      blocks.push_back(b);
    }
    current_block = b;
  }

  void to_vm(VM_builder &vm_builder) {
    for (auto b : blocks) {
      block_to_vm(b, vm_builder);
    }
    vm_builder.add_jump();
    vm_builder.update_jumps();
    vm_builder.add_halt();
  }
};
