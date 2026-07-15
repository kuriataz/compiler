CC = g++
CFLAGS = -Wall -g

all: kompilator

kompilator: lexer.o parser.o matches.o ir.o instructions.o ir_to_vm.o print_vm.o options.o optimizations.o
	$(CC) -o kompilator lexer.o parser.o matches.o ir.o instructions.o ir_to_vm.o print_vm.o options.o optimizations.o $(CFLAGS)


lexer.o: lexer.c
	$(CC) -c lexer.c $(CFLAGS)

parser.o: parser.tab.c parser.tab.h
	$(CC) -c parser.tab.c -Wall -g -o parser.o

matches.o: matches.cpp ir.hpp instructions.hpp blocks.hpp commands.hpp types.hpp vm_instructions.hpp ir_to_vm.hpp print_vm.hpp
	$(CC) -c matches.cpp $(CFLAGS)

ir.o: ir.cpp ir.hpp
	$(CC) -c ir.cpp $(CFLAGS)

optimizations.o: optimizations.cpp blocks.hpp
	$(CC) -c optimizations.cpp $(CFLAGS)

instructions.o: instructions.cpp instructions.hpp
	$(CC) -c instructions.cpp $(CFLAGS)

ir_to_vm.o: ir_to_vm.cpp ir_to_vm.hpp
	$(CC) -c ir_to_vm.cpp $(CFLAGS)

print_vm.o: print_vm.cpp print_vm.hpp
	$(CC) -c print_vm.cpp $(CFLAGS)

options.o: options.cpp options.hpp
	$(CC) -c options.cpp $(CFLAGS)

lexer.c: lexer.l parser.tab.h
	flex -o lexer.c lexer.l

parser.tab.c parser.tab.h: parser.y
	bison -d parser.y

clean:
	rm -f *.o kompilator lexer.c parser.tab.c parser.tab.h
