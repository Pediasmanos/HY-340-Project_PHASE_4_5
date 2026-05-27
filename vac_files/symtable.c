#include "symtable.h"
#include "scopespace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define bucketCount 509

symbol_table_entry **hash_table;
symbol_table_entry **scope_heads;
symbol_table_entry **scope_tails;
int headsNum = 5;

char* library_functions[] = {"print", "input", "objectmemberkeys", "objecttotalmembers", "objectcopy", "totalarguments", "argument",
"typeof", "strtonum", "sqrt", "cos", "sin", NULL};

/* hashing typou djb2 */
int symtable_hash(const char * name) {
    unsigned int h = 5381;
    while (*name){
        h = h * 33  ^ (unsigned char)*name++;
    }
    return h % bucketCount;
}

void symtable_initialization(void){
    scope_heads = malloc(headsNum * sizeof(symbol_table_entry *));
    scope_tails = malloc(headsNum * sizeof(symbol_table_entry *));
    for (int i = 0; i < headsNum; i++) {
        scope_heads[i] = NULL;
        scope_tails[i] = NULL;
    }

    hash_table = malloc(bucketCount *sizeof(symbol_table_entry*));  /* 509 buckets*/
    for (int i = 0; i < bucketCount; i++) {
        hash_table[i] = NULL;
    }

    for(int f=0; library_functions[f]; f++){
        symtable_insert(library_functions[f], LIBRARYFUNC, 0,0);
    }
    
}

symbol_table_entry* symtable_insert(const char *name, enum symbol_type type, int line, int scope) {
    /*create node*/
    symbol_table_entry *new = malloc(sizeof(symbol_table_entry));
    if (new == NULL) {
        exit(1);
    }
    /*initialize info*/
    new->name = malloc(strlen(name) + 1);
    if (new->name == NULL) {
        free(new);
        exit(1);
    }
    strcpy(new->name, name);
    new->type = type;
    new->line = line;
    new->scope = scope;
    new->active= 1;
    /*resize if needed*/
    int newNum = headsNum;
    while (scope > newNum - 1) {
        newNum = newNum * 2;
    }
    if (newNum != headsNum) {
        scope_heads = realloc(scope_heads, newNum * sizeof(symbol_table_entry *));
        scope_tails = realloc(scope_tails, newNum * sizeof(symbol_table_entry *));
        for (int i = headsNum; i < newNum; i++) {
            scope_heads[i] = NULL;
            scope_tails[i] = NULL;
        }
        headsNum = newNum;
    }
    /*insert to scope list*/
    new->next_scope_node = NULL;
    if (scope_heads[scope] == NULL) {
        scope_heads[scope] = new;
        scope_tails[scope] = new;
    } else {
        scope_tails[scope]->next_scope_node = new;
        scope_tails[scope] = new;
    }
    /*insert to hash table*/
    int bucket = symtable_hash(name);
    new->next_hash_table_node = hash_table[bucket];
    hash_table[bucket] = new;
    return new;
}

/* returns 0 if found, 1 when not found */
symbol_table_entry * list_lookup(const char * name, int scope){
    if(scope > headsNum - 1)  exit(1);
    
    symbol_table_entry * tmp = scope_heads[scope];
    
    while(tmp != NULL){
        if(tmp->active == 1 && strcmp(tmp->name, name) == 0){
            return tmp;
        }
        tmp = tmp->next_scope_node;
    }
    return NULL;
}

symbol_table_entry * hash_lookup(const char * name){
    int bucket = symtable_hash(name);
    symbol_table_entry * tmp = hash_table[bucket];
    
    while(tmp != NULL){
        if(tmp->active == 1 && strcmp(tmp->name, name) == 0){
            return tmp;
        }
        tmp = tmp->next_hash_table_node;
    }
    return NULL;
}

void hide(int scope) {
    if (scope > headsNum - 1) {
        exit(1);
    }
    symbol_table_entry * tmp = scope_heads[scope];
    while (tmp != NULL) {
        tmp->active = 0;
        tmp = tmp->next_scope_node;
    }
}

void print_symtable(FILE *yyout){
    int i = 0;
    char * type_names[] = {"library function", "user function", "global variable", "local variable", "formal argument"};
    fprintf(yyout,"\n");
    while (i < headsNum){
        if(scope_heads[i] == NULL){
            i++;
            continue;
        }
        fprintf(yyout, "\n-----------      Scope %d      -----------\n", i);
        symbol_table_entry * tmp = scope_heads[i];
        while(tmp != NULL){
            fprintf(yyout, "\"%s\" [%s] (line %d) (scope %d)\n", tmp->name, type_names[tmp->type] ,tmp->line, tmp->scope);
            tmp = tmp->next_scope_node;
        }
        i++;
    }
}
/* extra for grammar printing*/
void print_rules(char * string, int yylineno, int *prev_line, FILE *yyout){
    if(yylineno != *prev_line ){
        fprintf(yyout,"\n(line %d) ", yylineno);
        *prev_line = yylineno;
    }else{
        fprintf(yyout, ", ");
    } 
    fprintf(yyout, "%s", string);
}

void print_errors(struct parse_error *head, FILE *yyout) {
    if(head != NULL){
        fprintf(yyout, "\n\n-----------       Syntax Errors       -----------\n");
    }
    while (head != NULL) {
        fprintf(yyout, "Error at line %d: %s\n", head->linenum, head->message);
        head = head->next;
    }
}

void free_errors(struct parse_error *head) {   
    while (head != NULL) {
        struct parse_error *tmp = head;
        head = head->next;
        free(tmp->message);
        free(tmp);
    }
}
