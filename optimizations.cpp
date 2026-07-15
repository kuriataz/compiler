#include "blocks.hpp"
#include "instructions.hpp"
#include "ir.hpp"
#include <cstddef>
#include <cstdlib>
#include <limits>

void builder::remove_uses(instr *i) {
  for (auto b : blocks) {
    instr *current = b->head;
    for (int j = 0; j < b->size; ++j) {
      current->remove_use(i);
      current = current->next;
    }
  }
}
void builder::replace_uses(instr *old_instr, instr *new_instr) {
  for (auto b : blocks) {
    instr *current = b->head;
    for (int j = 0; j < b->size; ++j) {
      current->remove_use(old_instr);
      current->add_use(new_instr);
      current = current->next;
    }
  }
}

void builder::opt_fns() {
  std::vector<block *> to_remove;
  for (size_t i = 0; i < blocks.size(); ++i) {
    if (blocks[i]->is_main) {
      break;
    }
    if (blocks[i]->is_entry && std::find(called_fns.begin(), called_fns.end(),
                                         blocks[i]) == called_fns.end()) {
      to_remove.push_back(blocks[i]);
      int j = i;
      while (!blocks[j]->is_rtrn) {
        to_remove.push_back(blocks[j]);
      }
    }
  }

  for (auto &b : to_remove) {
    blocks.erase(std::remove(blocks.begin(), blocks.end(), b), blocks.end());
  }
}

void builder::unroll_for() {
  for_data f_data = set_unroll_for();
  if (!f_data.set_from_to) {
    return;
  }
  if (f_data.iters < 20) {

    instr *to_remove = blocks[f_data.check]->head;
    if (to_remove) {
      remove_uses(to_remove);
      to_remove = to_remove->next;
      while (to_remove != blocks[f_data.check]->head) {
        remove_uses(to_remove);
        to_remove = to_remove->next;
      }
    }

    instr *branch = blocks[f_data.header]->head->prev;
    branch->prev->next = branch->next;
    branch->next->prev = branch->prev;
    if (f_data.check == 0) {
      return;
    }
    blocks.erase(
        std::remove(blocks.begin(), blocks.end(), blocks[f_data.check]),
        blocks.end());

    int f_start = f_data.for_start;
    int f_end = f_data.for_end;
    int f_iters = f_data.iters;
    int insert_position = f_data.check;
    for (int k = 0; k < f_iters - 1; ++k) {
      for (int l = f_start; l <= f_end; ++l) {
        block *another_for = blocks[l];
        blocks.insert(blocks.begin() + insert_position, another_for);
        insert_position++;
      }

      if (k < f_iters - 2 && f_data.need_iter) {
        block *another_update = blocks[f_data.update];
        blocks.insert(blocks.begin() + insert_position, another_update);
        insert_position++;
      }
    }
  }
}

for_data builder::set_unroll_for() {
  instr *current = nullptr;
  for_data f_data;
  for (size_t i = 0; i < blocks.size(); ++i) {
    if (!blocks[i]->head) {
      continue;
    }
    current = blocks[i]->head;
    if (current->kind == instr_kind::e_for) {
      f_data.clear();
      f_data.iden_name = ((instr_for *)current)->name;
      f_data.header = i;

      bool to = false;
      bool from = false;

      instr_for *i_for = (instr_for *)current;
      if (i_for->start) {
        instr *iter = current->next;
        if (iter->kind == instr_kind::e_var) {
          if (iter->uses.size() > 2) {
            f_data.need_iter = true;
          }
        }
        instr *temp = current->next;
        while (temp->kind != instr_kind::e_load && temp != blocks[i]->head) {
          temp = temp->next;
        }
        instr_load *load_to = (instr_load *)temp;
        if (load_to->address->kind == instr_kind::e_const) {
          instr_const *to_const = (instr_const *)load_to->address;
          f_data.to = to_const->value;
          to = true;
        }
        temp = temp->next;
        while (temp->kind != instr_kind::e_load && temp != blocks[i]->head) {
          temp = temp->next;
        }
        instr_load *load_from = (instr_load *)temp;
        if (load_from->address->kind == instr_kind::e_const) {
          instr_const *from_const = (instr_const *)load_from->address;
          f_data.from = from_const->value;
          from = true;
        }

        if (to && from) {
          f_data.set_from_to = true;
          if (i_for->down) {
            f_data.iters = f_data.from - f_data.to + 1;
          } else {
            f_data.iters = f_data.to - f_data.from + 1;
          }
          if (f_data.iters < 0) {
            std::cerr << "Error: negative number of iterations\n";
            exit(EXIT_FAILURE);
          }

          set_for_data(f_data);
          break;
        }
      }
    }
  }
  return f_data;
}

void builder::set_for_data(for_data &f_data) {
  f_data.for_start = f_data.header + 1;

  for (size_t i = f_data.header; i < blocks.size(); ++i) {
    if (!blocks[i]->head) {
      continue;
    }
    if (blocks[i]->head->prev->kind == instr_kind::e_for_block) {
      instr_for_block *i_for_block = (instr_for_block *)blocks[i]->head->prev;
      if (i_for_block->name != f_data.iden_name) {
        continue;
      }
      if (i_for_block->start == false) {
        f_data.for_end = i;
        f_data.update = i + 1;
      }
    } else if (blocks[i]->head->prev->kind == instr_kind::e_for) {
      instr_for *i_for = (instr_for *)blocks[i]->head->prev;
      if (i_for->name != f_data.iden_name) {
        continue;
      }
      if (i_for->start == false) {
        f_data.check = i;
      }
    }
  }
}

void builder::replace_load(int start_block, instr *current, instr *value,
                           instr_store *store) {
  while (current != blocks[start_block]->head) {
    if (current->kind == instr_kind::e_load) {
      instr_load *load = (instr_load *)current;
      if (load->address->id == store->address->id) {
        load->address->uses.erase(std::remove(load->address->uses.begin(),
                                              load->address->uses.end(), load),
                                  load->address->uses.end());

        value->uses.push_back(load);

        load->address = value;
        load_map[load->id] = value;
      }
    } else if (current->kind == instr_kind::e_store) {
      instr_store *store2 = (instr_store *)current;
      if (store2->address->id == store->address->id) {
        return;
      }
    }
    current = current->next;
  }
  for (size_t i = start_block + 1; i < blocks.size(); ++i) {
    if (blocks[i]->head == nullptr) {
      continue;
    }
    current = blocks[i]->head;

    for (int j = 0; j < blocks[i]->size; ++j) {
      if (current->kind == instr_kind::e_load) {
        instr_load *load = (instr_load *)current;
        if (load->address->id == store->address->id) {
          load->address->uses.erase(std::remove(load->address->uses.begin(),
                                                load->address->uses.end(),
                                                load),
                                    load->address->uses.end());

          value->uses.push_back(load);

          load->address = value;
          load_map[load->id] = value;
        }
      } else if (current->kind == instr_kind::e_store) {
        instr_store *store2 = (instr_store *)current;
        if (store2->address->id == store->address->id) {
          return;
        }
      }
      current = current->next;
    }
  }
}

void builder::var_to_const() {
  instr *current = nullptr;
  for (size_t i = 0; i < blocks.size(); ++i) {
    if (!blocks[i]->head) {
      continue;
    }
    current = blocks[i]->head;
    for (int j = 0; j < blocks[i]->size; ++j) {
      if (current->kind == instr_kind::e_store) {

        instr_store *store = (instr_store *)current;
        instr *load = store->value;
        instr *value = load_map[store->value->id];

        if (load->kind == instr_kind::e_load) {
          instr_load *lload = (instr_load *)load;
          if (lload->address->kind == instr_kind::e_var_arg) {
            // continue;
            break;
          }
        }

        if (value && value->kind == instr_kind::e_const) {

          replace_load(i, current->next, value, store);
          instr *temp_current = current->next;

          while (temp_current != blocks[0]->head) {
            if (temp_current->kind == instr_kind::e_load) {
              instr_load *load = (instr_load *)temp_current;
              if (load->address->id == store->address->id) {
                load->address->uses.erase(
                    std::remove(load->address->uses.begin(),
                                load->address->uses.end(), load),
                    load->address->uses.end());

                value->uses.push_back(load);

                load->address = value;
                load_map[load->id] = value;
              }
            } else if (temp_current->kind == instr_kind::e_store) {
              instr_store *store2 = (instr_store *)temp_current;
              if (store2->address->id == store->address->id) {
                break;
              }
            }
            temp_current = temp_current->next;
          }
        }
      }
      current = current->next;
    }
  }
}

void builder::opt_const() {
  for (auto b : blocks) {
    if (b->head == nullptr) {
      return;
    }
    instr *current = b->head;

    do {
      bool overflow = false;
      if (current->kind == instr_kind::e_binary) {
        instr_binary *binary = (instr_binary *)current;
        instr *arg1 = load_map[binary->arg1->id];
        instr *arg2 = load_map[binary->arg2->id];

        if (arg1->kind == instr_kind::e_const &&
            arg2->kind == instr_kind::e_const) {
          instr_const *c1 = (instr_const *)arg1;
          instr_const *c2 = (instr_const *)arg2;
          long long result = 0;
          switch (binary->b_kind) {
          case binary_kind::e_add: {
            if ((c2->value > 0 &&
                 c1->value >
                     std::numeric_limits<long long>::max() - c2->value) ||
                (c2->value < 0 &&
                 c1->value <
                     std::numeric_limits<long long>::min() - c2->value)) {
              overflow = true;
              break;
            }

            result = c1->value + c2->value;
            break;
          }
          case binary_kind::e_sub: {

            if ((c2->value < 0 &&
                 c1->value >
                     std::numeric_limits<long long>::max() + c2->value) ||
                (c2->value > 0 &&
                 c1->value <
                     std::numeric_limits<long long>::min() + c2->value)) {
              overflow = true;
              break;
            }
            result = c1->value - c2->value;
            break;
          }
          case binary_kind::e_mul: {
            if (c1->value != 0 && c2->value != 0 &&
                ((c1->value > 0 && c2->value > 0 &&
                  c1->value >
                      std::numeric_limits<long long>::max() / c2->value) ||
                 (c1->value < 0 && c2->value < 0 &&
                  c1->value <
                      std::numeric_limits<long long>::max() / c2->value) ||
                 (c1->value > 0 && c2->value < 0 &&
                  c2->value <
                      std::numeric_limits<long long>::min() / c1->value) ||
                 (c1->value < 0 && c2->value > 0 &&
                  c1->value <
                      std::numeric_limits<long long>::min() / c2->value))) {
              overflow = true;
              break;
            }
            result = c1->value * c2->value;
            break;
          }
          case binary_kind::e_div: {
            if (c2->value == 0) {
              result = 0;
              break;
            }
            if (c1->value == std::numeric_limits<long long>::min() &&
                c2->value == -1) {
              overflow = true;
              break;
            }
            result = c1->value / c2->value;
            break;
          }
          case binary_kind::e_mod: {
            if (c2->value == 0) {
              result = 0;
              break;
            }
            result = c1->value % c2->value;
            break;
          }
          default:
            break;
          }
          if (overflow) {
            current = current->next;
            continue;
          }
          binary->arg1->remove_use(binary);
          binary->arg2->remove_use(binary);
          instr *new_const = new instr_const(
              current->id, result, false); // no store, so need to remove load
          new_const->next = current->next;
          new_const->prev = current->prev;
          current->prev->next = new_const;
          current->next->prev = new_const;
          current = new_const;

          if (current->next->kind == instr_kind::e_store) {
            instr_store *store_result = (instr_store *)current->next;
            store_result->need_load = false;
            new_const->uses.push_back(store_result);
            load_map[new_const->id] = new_const;
            store_result->value = new_const;
            store_result->uses.push_back(new_const);
          }
        }
      }
      current = current->next;
    } while (current != b->head);
  }
}

void builder::store_load_mask() {
  for (auto &b : blocks) {
    if (!b->head) {
      continue;
    }
    instr *current = b->head->next;
    for (int j = 1; j < b->size; ++j) {
      if (current->prev->kind == instr_kind::e_store &&
          current->kind == instr_kind::e_load) {

        instr_store *store = (instr_store *)current->prev;
        instr_load *load = (instr_load *)current;
        if (store->address->id == load->address->id) {
          remove_uses(load);
          current->prev->next = current->next;
          current->next->prev = current->prev;
        }
      }
      current = current->next;
    }
  }
}

void builder::opt_bin() {
  for (auto b : blocks) {
    if (b->head == nullptr) {
      return;
    }
    instr *current = b->head;
    for (int i = 0; i < b->size; ++i) {
      if (current->kind == instr_kind::e_binary) {
        instr_binary *i_b = (instr_binary *)current;
        instr *arg1 = load_map[i_b->arg1->id];
        instr *arg2 = load_map[i_b->arg2->id];

        if (i_b->b_kind == binary_kind::e_div &&
            arg2->kind == instr_kind::e_const) {
          instr_const *c_arg2 = (instr_const *)arg2;

          long long divisor = c_arg2->value;

          if (divisor == 1) {
            current->next->prev = current->prev;
            current->prev->next = current->next;
            remove_uses(current);
            for (auto u : current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = arg1;
              }
            }
          } else if (divisor > 0 && divisor < (2 << 16) &&
                     (divisor & (divisor - 1)) == 0) {
            int shifts = 0;
            while (divisor > 1) {
              divisor /= 2;
              ++shifts;
            }
            instr *original_current = current;
            instr_half *half = make_half(current->id, i_b->arg1);

            half->next = current->next;
            current->prev->next = half;
            current->next->prev = half;
            half->prev = current->prev;
            half->uses = current->uses;
            remove_uses(current);
            current = half;
            for (int s = 1; s < shifts; ++s) {
              instr_half *next_half = make_half(instr_counter++);

              next_half->next = current->next;
              current->next->prev = next_half;
              current->next = next_half;
              next_half->prev = current;
              next_half->uses = current->uses;

              current = next_half;
            }

            for (auto u : original_current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = current;
              }
            }
          }
          if (arg2->kind != instr_kind::e_const) {
            arg2->uses.erase(
                std::remove(arg2->uses.begin(), arg2->uses.end(), i_b->arg2),
                arg2->uses.end());
          }
        } else if (i_b->b_kind == binary_kind::e_mul &&
                   arg1->kind == instr_kind::e_const) {
          instr_const *c_arg1 = (instr_const *)arg1;

          long long factor = c_arg1->value;
          if (factor == 1) {
            current->next->prev = current->prev;
            current->prev->next = current->next;
            remove_uses(current);
            for (auto u : current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = arg2;
              }
            }
          } else if (factor > 0 && factor < (2 << 16) &&
                     ((factor & (factor - 1)) == 0)) {
            if (factor == 2) {
              instr_binary *add = make_binary(
                  binary_kind::e_add, instr_counter++, i_b->arg2, i_b->arg2);

              current->next->prev = add;
              current->prev->next = add;
              add->next = current->next;
              add->prev = current->prev;
              add->uses = current->uses;
              remove_uses(current);
              current = add;
              for (auto u : current->uses) {
                if (u->kind == instr_kind::e_load) {
                  instr_load *u_load = (instr_load *)u;
                  u_load->address = add;
                }
              }
            } else {
              int shifts = 0;
              while (factor > 1) {
                factor /= 2;
                ++shifts;
              }

              instr *original_current = current;
              instr_binary *add = make_binary(
                  binary_kind::e_add, instr_counter++, i_b->arg2, i_b->arg2);
              instr_store *store =
                  make_store(instr_counter++, original_current, add);
              store->next = current->next;
              store->prev = add;
              current->next->prev = store;
              current->prev->next = add;
              add->next = store;
              add->prev = current->prev;
              add->uses = current->uses;
              store->uses = current->uses;
              remove_uses(current);
              current = store;
              for (int s = 1; s < shifts; ++s) {
                instr_binary *next_add = make_binary(
                    binary_kind::e_add, instr_counter++, original_current);

                instr_store *next_store =
                    make_store(instr_counter++, original_current, next_add);

                next_store->next = current->next;
                next_store->prev = next_add;
                current->next->prev = next_store;
                current->next = next_add;
                next_add->prev = current;
                next_add->next = next_store;

                next_add->uses = current->uses;
                next_store->uses = current->uses;

                current = next_store;
              }
            }

          } else if (factor > 1 && factor < (2 << 8)) {
            instr *original_current = current;
            instr_binary *add = make_binary(binary_kind::e_add, current->id,
                                            i_b->arg2, i_b->arg2);

            add->next = current->next;
            current->prev->next = add;
            current->next->prev = add;
            add->prev = current->prev;
            add->uses = current->uses;
            current = add;
            remove_uses(current);
            for (int f = 2; f < factor; ++f) {
              instr_binary *next_add =
                  make_binary(binary_kind::e_add, instr_counter++, i_b->arg2);

              next_add->next = current->next;
              current->next->prev = next_add;
              current->next = next_add;
              next_add->prev = current;
              next_add->uses = current->uses;

              current = next_add;
            }
            for (auto u : original_current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = current;
              }
            }
          }
          if (arg1->kind != instr_kind::e_const) {
            arg1->uses.erase(
                std::remove(arg1->uses.begin(), arg1->uses.end(), i_b->arg1),
                arg1->uses.end());
          }
        } else if (i_b->b_kind == binary_kind::e_mul &&
                   arg2->kind == instr_kind::e_const) {
          instr_const *c_arg2 = (instr_const *)arg2;
          long long factor = c_arg2->value;

          if (factor == 1) {
            current->next->prev = current->prev;
            current->prev->next = current->next;
            remove_uses(current);
            for (auto u : current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = arg1;
              }
            }
          } else if (factor > 0 && factor < (2 << 16) &&
                     ((factor & (factor - 1)) == 0)) {

            if (factor == 2) {
              instr_binary *add = make_binary(
                  binary_kind::e_add, instr_counter++, i_b->arg1, i_b->arg1);

              current->next->prev = add;
              current->prev->next = add;
              add->next = current->next;
              add->prev = current->prev;
              add->uses = current->uses;
              remove_uses(current);
              current = add;
              for (auto u : current->uses) {
                if (u->kind == instr_kind::e_load) {
                  instr_load *u_load = (instr_load *)u;
                  u_load->address = add;
                }
              }
            } else {
              int shifts = 0;
              while (factor > 1) {
                factor /= 2;
                ++shifts;
              }
              instr *original_current = current;
              instr_binary *add = make_binary(
                  binary_kind::e_add, instr_counter++, i_b->arg1, i_b->arg1);
              instr_store *store =
                  make_store(instr_counter++, original_current, add);

              store->next = current->next;
              store->prev = add;
              current->next->prev = store;
              current->prev->next = add;
              add->next = store;
              add->prev = current->prev;
              add->uses = current->uses;
              store->uses = current->uses;
              remove_uses(current);
              current = store;
              for (int s = 1; s < shifts; ++s) {
                instr_binary *next_add = make_binary(
                    binary_kind::e_add, instr_counter++, original_current);

                instr_store *next_store =
                    make_store(instr_counter++, original_current, next_add);

                next_store->next = current->next;
                next_store->prev = next_add;
                current->next->prev = next_store;
                current->next = next_add;
                next_add->prev = current;
                next_add->next = next_store;

                next_add->uses = current->uses;
                next_store->uses = current->uses;

                current = next_store;
              }
            }
          } else if (factor > 1 && factor < (2 << 8)) {
            instr *original_current = current;
            instr_binary *add = make_binary(binary_kind::e_add, current->id,
                                            i_b->arg1, i_b->arg1);

            add->next = current->next;
            current->prev->next = add;
            current->next->prev = add;
            add->prev = current->prev;
            add->uses = current->uses;
            current = add;
            remove_uses(current);
            for (int f = 2; f < factor; ++f) {
              instr_binary *next_add =
                  make_binary(binary_kind::e_add, instr_counter++, i_b->arg1);

              next_add->next = current->next;
              current->next->prev = next_add;
              current->next = next_add;
              next_add->prev = current;
              next_add->uses = current->uses;

              current = next_add;
            }
            for (auto u : original_current->uses) {
              if (u->kind == instr_kind::e_load) {
                instr_load *u_load = (instr_load *)u;
                u_load->address = current;
              }
            }
          }
          if (arg2->kind != instr_kind::e_const) {
            arg2->uses.erase(
                std::remove(arg2->uses.begin(), arg2->uses.end(), i_b->arg2),
                arg2->uses.end());
            //   remove_uses(i_b->arg2);
          }
        }
      }
      current = current->next;
    }
  }
}

bool builder::opt_uses() {
  bool changed = false;
  for (auto b : blocks) {
    if (b->head == nullptr) {
      return false;
    }
    instr *current = b->head;
    for (int i = 0; i < b->size; ++i) {
      if (current->uses.size() == 0) {
        instr *tmp = current;
        if (current == b->head) {
          b->head = current->next;
        }
        tmp->prev->next = tmp->next;
        tmp->next->prev = tmp->prev;
        remove_uses(tmp);
        current = current->next;
        b->size--;
        changed = true;
      } else {
        current = current->next;
      }
    }
  }
  return changed;
}

void builder::opt_cnst() {
  var_to_const();
  opt_const();
}

void builder::optimize() {
  bool changed = true;
  while (changed) {
    changed = opt_uses();
    // store_load_mask();
  }
}