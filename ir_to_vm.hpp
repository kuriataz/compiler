#pragma once

#include "instructions.hpp"
#include "vm_instructions.hpp"
#include <map>
#include <vector>

#define CELL_OFFSET 16

struct VM_block {
  int id;
  int first_instr;
  std::vector<VM_instr *> instructions;

  VM_block(int id, int first_instr) : id(id), first_instr(first_instr) {}

  void print();

  int get_size() { return instructions.size(); }
};

struct consts_ids {
  std::vector<int> zeros;
  std::vector<int> ones;
  std::vector<int> neg_ones;

  void add_zero(int id) { zeros.push_back(id); }
  void add_one(int id) { ones.push_back(id); }
  void add_neg_one(int id) { neg_ones.push_back(id); }

  bool is_zero(int id) {
    return !(std::find(zeros.begin(), zeros.end(), id) == zeros.end());
  }
  bool is_one(int id) {
    return !(std::find(ones.begin(), ones.end(), id) == ones.end());
  }
  bool is_neg_one(int id) {
    return !(std::find(neg_ones.begin(), neg_ones.end(), id) == neg_ones.end());
  }
};
struct VM_builder {
  std::vector<VM_var *> variables;
  std::vector<VM_block *> blocks;
  bool was_main = false;
  std::vector<int> var_args;
  int current_block = 0;
  int cell_counter = 1;
  int start_main = 0;
  std::vector<cell *> cells;
  std::map<VM_jump *, int> unset_jumps;
  consts_ids consts;
  bool is_zero = false;
  bool is_one = false;
  bool is_neg_one = false;

  VM_builder() {
    for (int i = 0; i != CELL_OFFSET; i++) {
      cells.push_back(new cell(i));
    }
  }

  int get_size() {
    int size = 0;
    for (auto b : blocks) {
      size += b->get_size();
    }
    return size;
  }

  int get_number_of_blocks() { return blocks.size(); }

  void add_block(VM_block *b) {
    blocks.push_back(b);
    if (blocks.size() == 2) {
      make_jump(2);
      blocks[1]->first_instr = 1 + blocks[0]->get_size();
    }
  }

  void add_var_arg(int id) { var_args.push_back(id); }

  void add_jump();

  int get_block_first_instr(int id) {
    if (id < 0 || static_cast<size_t>(id) >= blocks.size()) {
      std::cerr << "Error: block's id out of range\n";
      return -1;
    }
    return blocks[id]->first_instr;
  }

  void add_halt();

  void insert(VM_instr *instr) {
    blocks[current_block]->instructions.push_back(instr);
  }

  VM_var *get_var(int id) {
    for (auto v : variables) {
      if (v->id == id) {
        return v;
      }
    }
    return nullptr;
  }
  void insert_to_block(VM_instr *instr, int id) {
    if (id < 0 || static_cast<size_t>(id) >= blocks.size()) {
      std::cerr << "Error: block not found\n";
      return;
    }
    blocks[id]->instructions.push_back(instr);
  }

  cell *get_cell(int id) {
    if (consts.is_zero(id)) {
      return get_raw_cell(CELL_0);
    }
    if (consts.is_one(id)) {
      return get_raw_cell(CELL_1);
    }
    if (consts.is_neg_one(id)) {
      return get_raw_cell(CELL_NEG_1);
    }

    for (auto c : cells) {
      if (c->id == id + CELL_OFFSET) {
        return c;
      }
    }
    std::cerr << "Error: cell not found\n";
    return nullptr;
  }
  cell *get_raw_cell(int id) {

    for (auto c : cells) {
      if (c->id == id) {
        return c;
      }
    }
    std::cerr << "Error: cell not found\n";
    return nullptr;
  }
  cell *make_cell(int id) {
    if (consts.is_zero(id)) {
      return get_raw_cell(CELL_0);
    }
    if (consts.is_one(id)) {
      return get_raw_cell(CELL_1);
    }
    if (consts.is_neg_one(id)) {
      return get_raw_cell(CELL_NEG_1);
    }
    for (auto c : cells) {
      if (c->id == id + CELL_OFFSET) {
        return c;
      }
    }
    cell *c = new cell(id + CELL_OFFSET);
    cells.push_back(c);
    cell_counter++;
    return c;
  }

  void print();

  void update_jumps();

  VM_instr *make_get(cell *address);
  VM_instr *make_put(cell *address);
  VM_instr *make_load(cell *address);
  VM_instr *make_lload(cell *address);
  VM_instr *make_store(cell *address);
  VM_instr *make_sstore(cell *address);
  VM_instr *make_loadi(cell *address);
  VM_instr *make_storei(cell *address);
  VM_instr *make_add(cell *address);
  VM_instr *make_sub(cell *address);
  VM_instr *make_addi(cell *address);
  VM_instr *make_subi(cell *address);
  VM_instr *make_set(long long value);
  VM_instr *make_half();
  VM_instr *make_jump(int value);
  VM_instr *make_jpos(int value);
  VM_instr *make_jzero(int value);
  VM_instr *make_jneg(int value);
  VM_instr *make_rtrn(cell *address);
  VM_instr *make_halt();
};

void block_to_vm(block *b, VM_builder &builder);

void generate_mul(VM_builder &builder, instr_binary *i_binary);
void generate_div(VM_builder &builder, instr_binary *i_binary);
void generate_mod(VM_builder &builder, instr_binary *i_binary);
