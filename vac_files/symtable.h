#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdio.h>
#include "scopespace.h"
extern struct parse_error *error_head;

enum symbol_type{
    LIBRARYFUNC,
    USERFUNC,
    GLOBALVAR,
    LOCALVAR,
    FORMALARG 
};

typedef struct symbol_table_entry{
    char * name;
    enum symbol_type type;
    int line;
    int scope;
    int active;
    scopespace_t space;
    unsigned offset;

    unsigned iaddress;
    unsigned totalLocals;

    unsigned funcendLabel;
    
    struct symbol_table_entry * next_hash_table_node;
    struct symbol_table_entry * next_scope_node;
}symbol_table_entry;

struct parse_error {
    char *message;
    int linenum;
    struct parse_error *next;
};

void symtable_initialization(void);
symbol_table_entry * symtable_insert(const char *name, enum symbol_type type, int line, int scope);
symbol_table_entry * list_lookup(const char * name, int scope);
symbol_table_entry * hash_lookup(const char * name);
void hide(int scope);
void print_symtable(FILE *yyout);
void print_rules(char * string, int yylineno, int *prev_line, FILE *yyout);
void print_errors(struct parse_error *head, FILE *yyout);
void free_errors(struct parse_error *head);

#endif