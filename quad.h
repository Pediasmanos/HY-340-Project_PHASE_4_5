#ifndef QUAD_H
#define QUAD_H

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#define EXPAND_SIZE 1024
#define CURR_SIZE (total*sizeof(quad))
#define NEW_SIZE (EXPAND_SIZE*sizeof(quad)+CURR_SIZE)
#define EMPTYLIST ((unsigned)-1)
#define loopcounter (lcs_top->counter)

extern struct lc_stack_t *lcs_top;

enum iopcode{
    Q_ASSIGN,
    Q_ADD,
    Q_SUB,
    Q_MUL,
    Q_DIV,
    Q_MOD,
    Q_UMINUS,
    Q_AND,
    Q_OR,
    Q_NOT,
    Q_IF_EQ,
    Q_IF_NOTEQ,
    Q_IF_LESSEQ,
    Q_IF_GREATEREQ,
    Q_IF_LESS,  
    Q_IF_GREATER,
    Q_JUMP, 
    Q_CALL,
    Q_PARAM,
    Q_RETURN,
    Q_GETRETVAL,
    Q_FUNCSTART,
    Q_FUNCEND,
    Q_TABLECREATE,
    Q_TABLEGETELEM,
    Q_TABLESETELEM
};
typedef enum iopcode iopcode;

enum expr_t{
    var_e,
    tableitem_e,
    programfunc_e,
    libraryfunc_e,
    arithexpr_e,
    boolexpr_e,
    assignexpr_e,
    newtable_e,
    constnum_e,
    constbool_e,
    conststring_e,
    nil_e
};
typedef enum expr_t expr_t;

struct expr{
    expr_t type;
    symbol_table_entry *sym;
    struct expr * index;
    struct expr * value;
    double numConst;
    char* strConst;
    unsigned char boolConst;
    struct expr* next;
    struct expr * prev;

    unsigned truelist;
    unsigned falselist;
};

typedef struct expr expr;

struct quad {
    iopcode op;
    expr *result;
    expr *arg1;
    expr *arg2;
    unsigned label;
    unsigned line;
};
typedef struct quad quad;

struct stmt_t {
    unsigned breakList;
    unsigned contList;
};
typedef struct stmt_t stmt_t;

struct lc_stack_t {
    struct lc_stack_t *next;
    unsigned counter;
};

struct for_t{
    unsigned test;
    unsigned enter;
};
typedef struct for_t for_t;

struct return_label{
    unsigned label;
    int return_num;
    struct return_label * next;
};
typedef struct return_label return_label;

/*--functions---*/
void expand(void);

void emit(
    iopcode op,
    expr* arg1,
    expr* arg2,
    expr* result,
    unsigned label,
    unsigned line
);

expr *newexpr(expr_t t);
expr *newexpr_conststring(char *s);
expr *newexpr_constnum(double num);
expr *newexpr_constbool(unsigned int b);
expr *newexpr_nil(void);

void resettemp(void);
char *newtempname(void);
symbol_table_entry *newtemp(void);
unsigned int istempname (char* s);
unsigned int istempexpr (expr* e);

expr * make_call(expr *lv, expr *reversed_elist);
expr * lvalue_expr(symbol_table_entry *sym);
unsigned nextquadlabel(void);

expr *emit_iftableitem(expr *e);
expr* member_item (expr* lv, char* name);
void patchlabel(unsigned quadNo, unsigned label);
int isArithExpr(expr * e);

unsigned newlist(unsigned i);
unsigned mergelist(unsigned l1, unsigned l2);
void patchlist(unsigned list, unsigned label);
expr* bool_check_expr(expr* e);

void make_stmt (stmt_t* s);
void push_loopcounter(void);
void pop_loopcounter(void);

void push_return_list(unsigned label, int return_num);
void pop_return_list(void);

expr * add_to_reversed_list(expr *reversed_elist, expr **reversed_elist_tail, expr *node);
void free_reversed_list(expr *reversed_elist);
void check_for_resize(expr ***head, expr ***tail, int count, int *max_size);

void print_expression(FILE* f, expr* e);
void print_quads(FILE* f);

#endif