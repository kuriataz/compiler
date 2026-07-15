#include "print_vm.hpp"
#include "ir_to_vm.hpp"
#include "vm_instructions.hpp"
#include <fstream>
#include <iostream>

void print_instr(std::ofstream &file, VM_instr *i) {
  switch (i->kind) {
  case VM_instr_kind::vm_get: {
    VM_get *i_get = (VM_get *)i;
    if (i_get == nullptr) {
      std::cout << "nullptr\n";
    }
    file << "GET " << i_get->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_put: {
    VM_put *i_put = (VM_put *)i;
    file << "PUT " << i_put->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_load: {
    VM_load *i_load = (VM_load *)i;
    file << "LOAD " << i_load->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_store: {
    VM_store *i_store = (VM_store *)i;
    file << "STORE " << i_store->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_loadi: {
    VM_loadi *i_loadi = (VM_loadi *)i;
    file << "LOADI " << i_loadi->address->id << "\n";
    break;
  }

  case VM_instr_kind::vm_storei: {
    VM_storei *i_storei = (VM_storei *)i;
    file << "STOREI " << i_storei->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_add: {
    VM_add *i_add = (VM_add *)i;
    file << "ADD " << i_add->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_sub: {
    VM_sub *i_sub = (VM_sub *)i;
    file << "SUB " << i_sub->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_addi: {
    VM_addi *i_addi = (VM_addi *)i;
    file << "ADDI " << i_addi->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_subi: {
    VM_subi *i_subi = (VM_subi *)i;
    file << "SUBI " << i_subi->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_set: {
    VM_set *i_set = (VM_set *)i;
    file << "SET " << i_set->value << "\n";
    break;
  }
  case VM_instr_kind::vm_half: {
    file << "HALF\n";
    break;
  }
  case VM_instr_kind::vm_jump: {
    VM_jump *i_jump = (VM_jump *)i;
    file << "JUMP " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jpos: {
    VM_jump *i_jump = (VM_jump *)i;
    file << "JPOS " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jzero: {
    VM_jump *i_jump = (VM_jump *)i;
    file << "JZERO " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jneg: {
    VM_jump *i_jump = (VM_jump *)i;
    file << "JNEG " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_rtrn: {
    VM_rtrn *i_rtrn = (VM_rtrn *)i;
    file << "RTRN " << i_rtrn->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_halt: {
    file << "HALT\n";
    break;
  }
  default:
    break;
  }
}
void print_instr(VM_instr *i) {
  std::cout << i->id << " ";
  switch (i->kind) {
  case VM_instr_kind::vm_get: {
    VM_get *i_get = (VM_get *)i;
    std::cout << "GET " << i_get->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_put: {
    VM_put *i_put = (VM_put *)i;
    std::cout << "PUT " << i_put->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_load: {
    VM_load *i_load = (VM_load *)i;
    std::cout << "LOAD " << i_load->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_store: {
    VM_store *i_store = (VM_store *)i;
    std::cout << "STORE " << i_store->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_loadi: {
    VM_loadi *i_loadi = (VM_loadi *)i;
    std::cout << "LOADI " << i_loadi->address->id << "\n";
    break;
  }

  case VM_instr_kind::vm_storei: {
    VM_storei *i_storei = (VM_storei *)i;
    std::cout << "STOREI " << i_storei->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_add: {
    VM_add *i_add = (VM_add *)i;
    std::cout << "ADD " << i_add->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_sub: {
    VM_sub *i_sub = (VM_sub *)i;
    std::cout << "SUB " << i_sub->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_addi: {
    VM_addi *i_addi = (VM_addi *)i;
    std::cout << "ADDI " << i_addi->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_subi: {
    VM_subi *i_subi = (VM_subi *)i;
    std::cout << "SUBI " << i_subi->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_set: {
    VM_set *i_set = (VM_set *)i;
    std::cout << "SET " << i_set->value << "\n";
    break;
  }
  case VM_instr_kind::vm_half: {
    std::cout << "HALF\n";
    break;
  }
  case VM_instr_kind::vm_jump: {
    VM_jump *i_jump = (VM_jump *)i;
    std::cout << "JUMP " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jpos: {
    VM_jump *i_jump = (VM_jump *)i;
    std::cout << "JPOS " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jzero: {
    VM_jump *i_jump = (VM_jump *)i;
    std::cout << "JZERO " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_jneg: {
    VM_jump *i_jump = (VM_jump *)i;
    std::cout << "JNEG " << i_jump->target << "\n";
    break;
  }
  case VM_instr_kind::vm_rtrn: {
    VM_rtrn *i_rtrn = (VM_rtrn *)i;
    std::cout << "RTRN " << i_rtrn->address->id << "\n";
    break;
  }
  case VM_instr_kind::vm_halt: {
    std::cout << "HALT\n";
    break;
  }
  default:
    break;
  }
}

void print_to_vm(const std::vector<VM_block *> &blocks,
                 const std::string &filename) {
  std::ofstream file(filename);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open file " << filename << " for writing\n";
    return;
  }

  for (VM_block *b : blocks) {
    for (VM_instr *i : b->instructions) {
      print_instr(file, i);
    }
  }

  file.close();
}
void print_to_vm(const std::vector<VM_block *> &blocks) {
  for (VM_block *b : blocks) {
    std::cout << "\nBlock " << b->id << "\n\n";
    for (VM_instr *i : b->instructions) {
      print_instr(i);
    }
  }
}