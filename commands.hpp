#pragma once

#include "types.hpp"
#include <string>
#include <vector>

enum struct command_kind {
  c_write,
  c_read,
  c_assign,
  c_if,
  c_if_else,
  c_for,
  c_for_down,
  c_while,
  c_repeat,
  c_call
};

struct command {
  command_kind kind;

  command(command_kind kind) : kind(kind) {}
  virtual ~command() = default;
};

struct command_read : public command {
  iden *identifier;

  command_read(command_kind kind, iden *identifier)
      : command(kind), identifier(identifier) {}

  ~command_read() override = default;
};

struct command_write : public command {
  val *value;

  command_write(command_kind kind, val *value) : command(kind), value(value) {}

  ~command_write() override = default;
};

struct command_call : public command {
  std::string identifier;
  std::vector<char *> args;

  command_call(command_kind kind, call *proc_call)
      : command(kind), identifier(proc_call->identifier),
        args(proc_call->args) {}

  ~command_call() override {
    for (auto a : args) {
      delete a;
    }
  }
};

struct command_assign : public command {
  iden *identifier;
  expr *e;

  command_assign(command_kind kind, iden *identifier, expr *e)
      : command(kind), identifier(identifier), e(e) {}

  ~command_assign() override = default;
};

struct command_if_else : public command {
  cond *condition;
  std::vector<command *> *true_commands;
  std::vector<command *> *false_commands;

  command_if_else(command_kind kind, cond *condition,
                  std::vector<command *> *true_commands,
                  std::vector<command *> *false_commands)
      : command(kind), condition(condition), true_commands(true_commands),
        false_commands(false_commands) {}

  ~command_if_else() override {
    for (auto cmd : *true_commands) {
      delete cmd;
    }
    delete true_commands;

    if (false_commands) {
      for (auto cmd : *false_commands) {
        delete cmd;
      }
      delete false_commands;
    }
    delete condition;
  }
};

struct command_if : public command {
  cond *condition;
  std::vector<command *> *commands;

  command_if(command_kind kind, cond *condition,
             std::vector<command *> *commands)
      : command(kind), condition(condition), commands(commands) {}

  ~command_if() override {
    for (auto cmd : *commands) {
      delete cmd;
    }
    delete commands;
    delete condition;
  }
};

struct command_while : public command {
  cond *condition;
  std::vector<command *> *commands;

  command_while(command_kind kind, cond *condition,
                std::vector<command *> *commands)
      : command(kind), condition(condition), commands(commands) {}

  ~command_while() override {
    for (auto cmd : *commands) {
      delete cmd;
    }
    delete commands;
    delete condition;
  }
};

struct command_repeat : public command {
  cond *condition;
  std::vector<command *> *commands;

  command_repeat(command_kind kind, cond *condition,
                 std::vector<command *> *commands)
      : command(kind), condition(condition), commands(commands) {}

  ~command_repeat() override {
    for (auto cmd : *commands) {
      delete cmd;
    }
    delete commands;
    delete condition;
  }
};

struct command_for : public command {
  iden *identifier;
  // std::string identifier;
  val *from;
  val *to;
  std::vector<command *> *commands;

  command_for(command_kind kind, iden *identifier, val *from, val *to,
              std::vector<command *> *commands)
      : command(kind), identifier(identifier), from(from), to(to),
        commands(commands) {}

  ~command_for() override {
    for (auto cmd : *commands) {
      delete cmd;
    }
    delete commands;
  }
};