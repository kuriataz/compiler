#pragma once

#include "ir_to_vm.hpp"
#include <vector>

void print_to_vm(const std::vector<VM_block *> &blocks,
                 const std::string &filename);
void print_to_vm(const std::vector<VM_block *> &blocks);