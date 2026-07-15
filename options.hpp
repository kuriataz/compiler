#pragma once

#include <string>
#include <vector>

struct Option_Definition {
  std::string short_name;
  int id = 0;
  bool mandatory_argument = false;
};

struct Option {
  int id = 0;
  std::string value;

  Option(int id) { this->id = id; }

  Option(int id, std::string value) {
    this->id = id;
    this->value = value;
  }
};

struct Parse_Result {
  std::vector<Option> options;
  std::vector<std::string> arguments;
};

Parse_Result parse_options(int argc, char **argv, Option_Definition defs[],
                           int size);