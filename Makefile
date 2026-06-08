CC      = gcc
CFLAGS  = -Wall -Wextra -g

all: vac avm

vac_files/al.c: vac_files/lexer.l vac_files/alpha_token.h
	flex --outfile=vac_files/al.c vac_files/lexer.l

vac_files/parser.c: vac_files/parser.y vac_files/alpha_token.h vac_files/symtable.h 
	bison --yacc --defines --output=vac_files/parser.c vac_files/parser.y

vac: vac_files/al.c vac_files/parser.c vac_files/symtable.c vac_files/quad.c vac_files/scopespace.c vac_files/t_code.c vac_files/alpha_token.h vac_files/symtable.h vac_files/quad.h vac_files/scopespace.h vac_files/t_code.h
	$(CC) $(CFLAGS) vac_files/al.c vac_files/parser.c vac_files/symtable.c vac_files/quad.c vac_files/scopespace.c vac_files/t_code.c -o vac

avm: vm.c vm.h vm_extras.c alpha_stdlib.c
	$(CC) $(CFLAGS) vm.c vm_extras.c alpha_stdlib.c -o avm -lm

clean:
	rm -f vac_files/al.c vac_files/parser.c vac_files/parser.h vac quads.txt a.abc avm vaclogs.txt

