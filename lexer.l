%option noyywrap
%option nounput

%{
#include <vector>
#include "parser.tab.h"
#include <stdio.h>
#include <string>
#include <limits.h>

%}


identifier      [_a-z]+
number          [0-9]+

%%

"#".*            {}

{identifier}     { yylval.str = strdup(yytext); return IDENTIFIER; }
{number}         {
                    char *endptr;
                    long long value = strtoll(yytext, &endptr, 10);
                    if (*endptr != '\0') {
                        printf("wrong number: %s\n", yytext);
                    }
                    if (value == LLONG_MAX && (strcmp(yytext, "9223372036854775808") == 0)){
                        value = value + 1;
                    }
                    if (value >= LLONG_MAX || value < LLONG_MIN) {
                        printf("overflow: %s\n", yytext);
                    }
                    yylval.num = value;
                    return NUMBER;
                 }

"PROGRAM"        { return PROGRAM; }
"IS"             { return IS; }
"BEGIN"          { return BEGIN_TOKEN; }
"END"            { return END; }
"PROCEDURE"      { return PROCEDURE; }
"FOR"            { return FOR; }
"FROM"           { return FROM; }
"TO"             { return TO; }
"DOWNTO"         { return DOWNTO; }
"DO"             { return DO; }
"ENDFOR"         { return ENDFOR; }
"IF"             { return IF; }
"THEN"           { return THEN; }
"ELSE"           { return ELSE; }
"ENDIF"          { return ENDIF; }
"WHILE"          { return WHILE; }
"ENDWHILE"       { return ENDWHILE; }
"REPEAT"         { return REPEAT; }
"UNTIL"          { return UNTIL; }
"WRITE"          { return WRITE; }
"READ"           { return READ; }
"T"              { return T; }
":="             { return ASSIGN; }
"="              { return EQUAL; }
"!="             { return NOT_EQUAL; }
">"              { return GREATER; }
"<"              { return LESS; }
">="             { return GREATER_EQUAL; }
"<="             { return LESS_EQUAL; }
"+"              { return PLUS; }
"-"              { return MINUS; }
"*"              { return MULTIPLY; }
"/"              { return DIVIDE; }
"%"              { return MODULO; }
";"              { return SEMICOLON; }
":"              { return COLON; }
","              { return COMMA; }
"("              { return LPAREN; }
")"              { return RPAREN; }
"["              { return LBRACKET; }
"]"              { return RBRACKET; }
\n               { yylineno++; }
[ \t]+           {}

.                { printf("Undefinded symbol: %s\n", yytext); }

%%
