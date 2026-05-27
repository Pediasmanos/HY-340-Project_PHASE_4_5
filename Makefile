CC      = gcc
CFLAGS  = -Wall -Wextra -g

all: parser

al.c: lexer.l alpha_token.h
	flex --outfile=al.c lexer.l

parser.c: parser.y alpha_token.h symtable.h 
	bison --yacc --defines --output=parser.c parser.y

parser: al.c parser.c symtable.c quad.c scopespace.c t_code.c alpha_token.h symtable.h quad.h scopespace.h t_code.h
	$(CC) $(CFLAGS) al.c parser.c symtable.c quad.c scopespace.c t_code.c -o parser 

clean:
	rm -f al.c parser.c parser.h parser quads.txt

