%{
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include "instructions.hpp"
#include "matches.hpp"
#include "commands.hpp"
#include "options.hpp"
#include "types.hpp"
#include <cstring>

extern int yyleng;
extern char *yytext;
extern FILE *yyin, *yyout;
extern int yylineno;

void yyerror(const char *msg);
int yylex();
int exprr_counter = 0;
int condd_counter = 0;
%}

%union {
    long long num;
    char *str;
    std::vector<char*> *vec_str;
    struct instr *instr_ptr;
    struct command *com;
    struct expr *exp;
    struct cond *condd;
    struct val *vall;
    struct iden *identifierr;
    struct decl *decll;
    struct call *calll;
    struct argument *argg;
    std::vector<argument*> *vec_args;
    std::vector<decl*> *vec_decl;
    std::vector<iden*> *vec_iden;
    std::vector<struct command*> *vec_commands;
}

%token <str> IDENTIFIER
%token <num> NUMBER
%token T
%token PROGRAM IS BEGIN_TOKEN END PROCEDURE FOR FROM TO DOWNTO DO ENDFOR
%token IF THEN ELSE ENDIF WHILE ENDWHILE REPEAT UNTIL WRITE READ
%token EQUAL NOT_EQUAL GREATER LESS GREATER_EQUAL LESS_EQUAL
%token PLUS MINUS MULTIPLY DIVIDE MODULO ASSIGN SEMICOLON COMMA COLON
%token LPAREN RPAREN LBRACKET RBRACKET

%type <vec_str> args
%type <vec_args> args_decl
%type <vec_commands> commands
%type <com> command
%type <exp> expression
%type <condd> condition
%type <vall> value
%type <vec_decl> declarations
%type <identifierr> identifier
%type <calll> proc_call
%type <str> proc_head

%destructor {
    delete $$;
} <com>
%destructor {
    for (auto ptr : *$$) delete ptr;
    delete $$;
} <vec_commands>
%destructor {
    for (auto ptr : *$$) delete ptr;
    delete $$;
} <vec_decl>
%destructor {
    free($$);
} <str>


%%

program_all: procedures main
           ;

procedures: procedures PROCEDURE proc_head IS declarations BEGIN_TOKEN commands END {
        match_function($3, $7, $5);
           }
          | procedures PROCEDURE proc_head IS BEGIN_TOKEN commands END {
        match_function($3, $6);
           }
          |
          ;

main: PROGRAM IS declarations BEGIN_TOKEN commands END {
        match_main($5, $3);
     }
    | PROGRAM IS BEGIN_TOKEN commands END {
        match_main($4);
     }
    ;

commands: commands command {
            $$ = $1;
            $$->push_back($2);
          }
        | command {
            $$ = new std::vector<struct command*>();
            $$->push_back($1);
        }
        ;

command: identifier ASSIGN expression SEMICOLON {
          $$ = new command_assign(command_kind::c_assign, $1, $3);
         }
       | IF condition THEN commands ELSE commands ENDIF {
          $$ = new command_if_else(command_kind::c_if_else, $2, $4, $6);
         }
       | IF condition THEN commands ENDIF {
          $$ = new command_if(command_kind::c_if, $2, $4);
         }
       | WHILE condition DO commands ENDWHILE {
          $$ = new command_while(command_kind::c_while, $2, $4);
         }
       | REPEAT commands UNTIL condition SEMICOLON {
          $$ = new command_repeat(command_kind::c_repeat, $4, $2);
         }
       | FOR IDENTIFIER FROM value TO value DO commands ENDFOR {

          iden *i = new iden($2);
          $$ = new command_for(command_kind::c_for, i, $4, $6, $8);
          // $$ = new command_for(command_kind::c_for, $2, $4, $6, $8);
         }
       | FOR IDENTIFIER FROM value DOWNTO value DO commands ENDFOR {
          iden *i = new iden($2);
          $$ = new command_for(command_kind::c_for_down, i, $4, $6, $8);
          // $$ = new command_for(command_kind::c_for_down, $2, $4, $6, $8);
         }
       | proc_call SEMICOLON {
          $$ = new command_call(command_kind::c_call, $1);
         }
       | READ identifier SEMICOLON {
          $$ = new command_read(command_kind::c_read, $2);
         }
       | WRITE value SEMICOLON {
          $$ = new command_write(command_kind::c_write, $2);
         }
       ;

proc_head: IDENTIFIER LPAREN args_decl RPAREN {
            $$ = $1;
            match_func_head($1, $3);
           }
         ;

proc_call: IDENTIFIER LPAREN args RPAREN {
              $$ = new call($1, $3);
           }
         ;

declarations: declarations COMMA IDENTIFIER {
                $$ = $1;
                iden *i = new iden($3);
                decl *d = new decl(i);
                $$->push_back(d);
               }
            | declarations COMMA IDENTIFIER LBRACKET NUMBER COLON NUMBER RBRACKET {
                $$ = $1;
                iden *i = new iden($3);
                decl *d = new decl(i, $5, $7);
                $$->push_back(d);
               }
            | declarations COMMA IDENTIFIER LBRACKET MINUS NUMBER COLON MINUS NUMBER RBRACKET {
                $$ = $1;
                iden *i = new iden($3);
                decl *d = new decl(i, -$6, -$9);
                $$->push_back(d);
               }
            | declarations COMMA IDENTIFIER LBRACKET MINUS NUMBER COLON NUMBER RBRACKET {
                $$ = $1;
                iden *i = new iden($3);
                decl *d = new decl(i, -$6, $8);
                $$->push_back(d);
               }
            | IDENTIFIER {
                $$ = new std::vector<decl*>();
                iden *i = new iden($1);
                decl *d = new decl(i);
                $$->push_back(d);
               }
            | IDENTIFIER LBRACKET NUMBER COLON NUMBER RBRACKET {
                $$ = new std::vector<decl*>();
                iden *i = new iden($1);
                decl *d = new decl(i, $3, $5);
                $$->push_back(d);
               }
            | IDENTIFIER LBRACKET MINUS NUMBER COLON MINUS NUMBER RBRACKET {
                $$ = new std::vector<decl*>();
                iden *i = new iden($1);
                decl *d = new decl(i, -$4, -$7);
                $$->push_back(d);
               }
            | IDENTIFIER LBRACKET MINUS NUMBER COLON NUMBER RBRACKET {
                $$ = new std::vector<decl*>();
                iden *i = new iden($1);
                decl *d = new decl(i, -$4, $6);
                $$->push_back(d);
               }
            ;

args_decl: args_decl COMMA IDENTIFIER {
              argument *a = new argument($3, argument_kind::e_single);
              $$->push_back(a);
           }
         | args_decl COMMA T IDENTIFIER {
              argument *a = new argument($4, argument_kind::e_array);
              $$->push_back(a);
           }
         | IDENTIFIER {
              $$ = new std::vector<argument*>();
              argument *a = new argument($1, argument_kind::e_single);
              $$->push_back(a);
           }
         | T IDENTIFIER {
              $$ = new std::vector<argument*>();
              argument *a = new argument($2, argument_kind::e_array);
              $$->push_back(a);
           }
         ;

args: args COMMA IDENTIFIER {
        $$ = $1;
        $$->push_back($3);
    }
    | IDENTIFIER {
        $$ = new std::vector<char*>();
        $$->push_back($1);
    }
    ;

expression: value {
              $$ = new expr(exprr_counter++, $1);
          }
          | value PLUS value {
              $$ = new expr(binary_kind::e_add, exprr_counter++, $1, $3);
          }
          | value MINUS value {
              $$ = new expr(binary_kind::e_sub, exprr_counter++, $1, $3);
            }
          | value MULTIPLY value {
              $$ = new expr(binary_kind::e_mul, exprr_counter++, $1, $3);
            }
          | value DIVIDE value {
              $$ = new expr(binary_kind::e_div, exprr_counter++, $1, $3);
            }
          | value MODULO value {
              $$ = new expr(binary_kind::e_mod, exprr_counter++, $1, $3);
            }
          ;

condition: value EQUAL value {
              $$ = new cond(condition_kind::e_eq, condd_counter++, $1, $3);
           }
         | value NOT_EQUAL value {
              $$ = new cond(condition_kind::e_neq, condd_counter++, $1, $3);
           }
         | value GREATER value {
              $$ = new cond(condition_kind::e_gr, condd_counter++, $1, $3);
           }
         | value LESS value {
              $$ = new cond(condition_kind::e_le, condd_counter++, $1, $3);
           }
         | value GREATER_EQUAL value {
              $$ = new cond(condition_kind::e_geq, condd_counter++, $1, $3);
           }
         | value LESS_EQUAL value {
              $$ = new cond(condition_kind::e_leq, condd_counter++, $1, $3);
           }
         ;

value: NUMBER {
        $$ = new val(val_kind::e_number, $1);
    }
    | MINUS NUMBER {
        $$ = new val(val_kind::e_number, -$2);
    }
    | identifier {
        $$ = new val(val_kind::e_identifier, $1);
    }
    ;

identifier: IDENTIFIER {
              $$ = new iden($1);
            }
          | IDENTIFIER LBRACKET IDENTIFIER RBRACKET {
              $$ = new iden($1, $3);
            }
          | IDENTIFIER LBRACKET NUMBER RBRACKET {
              $$ = new iden($1, $3);
            }
          | IDENTIFIER LBRACKET MINUS NUMBER RBRACKET {
              $$ = new iden($1, -$4);
            }
          ;

%%

void yyerror(const char *msg) {
    fprintf(stderr, "Error at line %d: %s\n", yylineno, msg);
}


int main(int argc, char **argv) {
  if (argc < 3) {
      fprintf(stderr, "Usage: %s <input_file> <output_file>\n", argv[0]);
      return 1;
  }

  FILE *input = fopen(argv[1], "r");
  if (!input) {
      perror("Cannot open input file");
      return 1;
  }

  FILE *output = fopen(argv[2], "w");
  if (!output) {
      perror("Cannot open output file");
      fclose(input);
      return 1;
  }

  set_output_file(argv[2]);
  yyin = input;


  constexpr int opt_binary = 0;
  constexpr int opt_uses = 1;
  constexpr int opt_fns = 2;
  constexpr int opt_const = 3;
  constexpr int opt_for = 4;

  Option_Definition definitions[] = {{"-b", opt_binary, false},
                                    {"-f", opt_fns, false},
                                    {"-c", opt_const, false},
                                    {"-r", opt_for, false},
                                    {"-u", opt_uses, false}};

  Parse_Result result = parse_options(argc, argv, definitions, 4);

  bool binary = true;
  bool uses = true;
  bool fns = true;
  bool cnts = true;
  bool o_for = true;

  for (Option const &option : result.options) {
    switch (option.id) {
      case opt_binary:{
        binary = false;
        break;
      }
      case opt_uses:{
        uses = false;
        break;
      }
      case opt_fns:{
        fns = false;
        break;
      }
      case opt_for:{
        o_for = false;
        break;
      }
      case opt_const:{
        cnts = false;
        break;
      }
    }
  }

  set_optimization(binary, uses, fns, cnts, o_for);


  yyparse();

  fclose(input);
  fclose(output);
  return 0;
}
