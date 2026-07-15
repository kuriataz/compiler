#pragma once
#include "commands.hpp"
#include "types.hpp"
#include <string>
#include <vector>

void set_output_file(std::string file);
void set_optimization(bool binary, bool uses, bool fns, bool cnts, bool o_for);
// void set_output_file(FILE *file);

instr *get_from_map(long long value);
instr *get_from_map(std::string value);
function *get_fn_from_map(std::string value);
void clear_maps();

void handle_commands(std::vector<command *> *commands, block **block,
                     std::string forbbiden_fn = "", int fn_id = -1,
                     val *iter_val = nullptr);

void match_main(std::vector<command *> *commands,
                std::vector<decl *> *declarations = 0);

void match_number(const int p, const long long value);

char *num2string(long long num);

void make_expression(char *value);
void match_binary(std::string p, val *left, val *right, enum binary_kind kind,
                  block *block);
void match_write(val *value, block *block);
void match_read(iden *identifier, block *block);
void match_declaration(decl *d, block *block);
void match_arg(std::string identifier, block *block);
void match_const(long long number, block *block);
void match_assignment(iden *identifier, expr *e, block *block);
void match_get_ptr(iden *identifier, block *block, instr **address);
void match_condition(cond *condition, block *block);
void match_func_head(char *identifier, std::vector<argument *> *args);

void match_function(const char *identifier, std::vector<command *> *commands,
                    std::vector<decl *> *declarations = 0);
void match_func_call(std::string identifier, std::vector<char *> *args,
                     block *block);

block *match_while(cond *condition, std::vector<command *> *commands,
                   block *entry_block);
block *match_repeat(cond *condition, std::vector<command *> *commands,
                    block *entry_block);
block *match_if(cond *condition, std::vector<command *> *commands,
                block *current_block);
block *match_if_else(cond *condition, std::vector<command *> *true_commands,
                     std::vector<command *> *false_commands,
                     block *entry_block);
block *match_for(iden *identifier, val *from, val *to,
                 std::vector<command *> *commands, block *entry_block,
                 bool down);