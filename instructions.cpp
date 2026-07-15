#include "instructions.hpp"
#include "blocks.hpp"
#include <ostream>

std::string to_string(instr_kind kind) {
  switch (kind) {
  case instr_kind::e_binary:
    return "binary";
  case instr_kind::e_cond:
    return "cond";
  case instr_kind::e_branch_c:
    return "branch_c";
  case instr_kind::e_branch_u:
    return "branch_u";
  case instr_kind::e_store:
    return "store";
  case instr_kind::e_call:
    return "call";
  case instr_kind::e_var:
    return "var";
  case instr_kind::e_var_arg:
    return "var_arg";
  case instr_kind::e_read:
    return "read";
  case instr_kind::e_write:
    return "write";
  case instr_kind::e_const:
    return "const";
  case instr_kind::e_load:
    return "load";
  case instr_kind::e_return:
    return "return";
  case instr_kind::e_half:
    return "half";
  case instr_kind::e_set_arg:
    return "set_arg";
  case instr_kind::e_for:
    return "for";
  case instr_kind::e_for_block:
    return "for_block";
  case instr_kind::e_main:
    return "main";
  case instr_kind::e_get_ptr:
    return "get_ptr";
  default:
    return "unknown";
  }
}

std::ostream &operator<<(std::ostream &os, const instr &i) {
  os << "Instruction ID: " << i.id << ", Kind: " << to_string(i.kind);
  return os;
}

// void instr_var_arr::add_element(instr_var *e) {
//   if (arr.size() >= size) {
//     std::cerr << "Error: to many elements in array\n";
//   }
//   arr.push_back(e);
// }

void block::print() {
  std::cout << "\nBlock " << id << ": \n";
  instr *current = head;
  if (head == nullptr) {
    return;
  }
  do {
    switch (current->kind) {
    case instr_kind::e_var: {
      std::cout << "\n%" << current->id << "=" << to_string(current->kind);
      break;
    }
    case instr_kind::e_var_arg: {
      std::cout << "\n%" << current->id << "=" << to_string(current->kind);
      break;
    }
    case instr_kind::e_const: {
      std::cout << "\n%" << current->id << "=" << to_string(current->kind);
      break;
    }
    case instr_kind::e_write: {
      instr_write *write = (instr_write *)current;
      std::cout << "\n"
                << to_string(current->kind) << " %" << write->address->id;
      break;
    }
    case instr_kind::e_main: {
      // instr_main *main = (instr_main *)current;
      std::cout << "\n" << to_string(current->kind);
      break;
    }
    case instr_kind::e_for: {
      std::cout << "\n" << to_string(current->kind);
      break;
    }
    case instr_kind::e_for_block: {
      std::cout << "\n" << to_string(current->kind);
      break;
    }
    case instr_kind::e_read: {
      instr_read *read = (instr_read *)current;
      std::cout << "\n"
                << to_string(current->kind) << " %" << read->address->id;
      break;
    }
    case instr_kind::e_binary: {
      instr_binary *binary = (instr_binary *)current;
      if (!binary->arg1) {
        std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                  << " %0" << " %" << binary->arg2->id;

      } else {
        std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                  << " %" << binary->arg1->id << " %" << binary->arg2->id;
      }
      break;
    }
    case instr_kind::e_cond: {
      instr_cond *cond = (instr_cond *)current;
      if (cond->arg2 == nullptr) {
        std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                  << " %" << cond->arg1->id;
        break;
      }
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << cond->arg1->id << " %" << cond->arg2->id;
      break;
    }
    case instr_kind::e_store: {
      instr_store *store = (instr_store *)current;
      std::cout << "\n"
                << to_string(current->kind) << " %" << store->address->id
                << " %" << store->value->id;
      break;
    }
    case instr_kind::e_set_arg: {
      instr_set_arg *set_arg = (instr_set_arg *)current;
      std::cout << "\n"
                << to_string(current->kind) << " %" << set_arg->arg->id << " %"
                << set_arg->param->id;
      break;
    }
    case instr_kind::e_load: {
      instr_load *load = (instr_load *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << load->address->id;
      break;
    }
    case instr_kind::e_call: {
      instr_call *call = (instr_call *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << call->fn_block->id;
      break;
    }
    case instr_kind::e_branch_u: {
      instr_branch_uncond *branch_u = (instr_branch_uncond *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << branch_u->target->id;
      break;
    }
    case instr_kind::e_branch_c: {
      instr_branch_cond *branch_c = (instr_branch_cond *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << branch_c->condition->id
                << " %" // instr_map[condition->string_id]->id - would be better
                << branch_c->true_target->id << " %"
                << branch_c->false_target->id;
      break;
    }
    case instr_kind::e_get_ptr: {
      instr_get_ptr *get_ptr = (instr_get_ptr *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << get_ptr->array->id << " %" << get_ptr->offset->id;
      break;
    }
    case instr_kind::e_return: {
      instr_return *ret = (instr_return *)current;
      std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                << " %" << ret->fn_id;
      break;
    }
    case instr_kind::e_half: {
      instr_half *half = (instr_half *)current;
      if (!half->arg) {
        std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                  << " %0";
        break;
      } else {
        std::cout << "\n%" << current->id << "=" << to_string(current->kind)
                  << " %" << half->arg->id;
        break;
      }
    }
    default: {
      std::cout << "\n%" << current->id << " " << to_string(current->kind);
      break;
    }
    }
    current = current->next;
  } while (current != head);
  std::cout << "\n";
}

void block::append(instr *i) {
  if (i->kind == instr_kind::e_branch_u) {
    instr_branch_uncond *uncond = (instr_branch_uncond *)i;
    if (uncond->target->id == this->id + 1) {
      return;
    }
  }
  if (head == nullptr) {
    head = i;
    i->next = i;
    i->prev = i;
  } else {
    i->next = head;
    i->prev = head->prev;
    head->prev->next = i;
    head->prev = i;
  }
  ++size;
}
