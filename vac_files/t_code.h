#ifndef T_CODE_H
#define T_CODE_H

#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "quad.h"
#include "symtable.h"
#include "scopespace.h"

#define EXPAND_SIZE_INSTR 1024
#define CURR_SIZE_INSTR (totalInstructions * sizeof(instruction))
#define NEW_SIZE_INSTR (EXPAND_SIZE_INSTR*sizeof(instruction)+CURR_SIZE_INSTR)

enum vmarg_t {
    label_a     = 0,
    global_a    = 1,
    formal_a    = 2,
    local_a     = 3,
    number_a    = 4,
    string_a    = 5,
    bool_a      = 6,
    nil_a       = 7,
    userfunc_a  = 8,
    libfunc_a   = 9,
    retval_a    = 10

};
typedef enum vmarg_t vmarg_t;

enum vmopcode {
    assign_v,
    add_v,
    sub_v,
    mul_v,
    div_v,
    mod_v,
    uminus_v,
    and_v,
    or_v,
    not_v,
    jeq_v,  
    jne_v,
    jle_v,
    jge_v,
    jlt_v,
    jgt_v,
    jump_v,
    call_v,
    pusharg_v,  
    funcenter_v,
    funcexit_v,
    newtable_v,
    tablegetelem_v,
    tablesetelem_v,
    nop_v
};
typedef enum vmopcode vmopcode;

struct vmarg {
    vmarg_t type;
    unsigned val;
};
typedef struct vmarg vmarg;

struct instruction {
    vmopcode opcode;
    vmarg result;
    vmarg arg1;
    vmarg arg2;
    unsigned srcLine;
};
typedef struct instruction instruction;

struct userfunc {
    unsigned address;
    unsigned localSize;
    char* id;
};
typedef struct userfunc userfunc;

void make_operand(expr *e, vmarg * arg);
void make_numberoperand(vmarg* arg, double val);
void make_booloperand(vmarg* arg, unsigned val);
void make_retvaloperand(vmarg* arg);

unsigned consts_newstring(char* s);
unsigned consts_newnumber(double n);
unsigned libfuncs_newused(char *s);
unsigned userfuncs_newfunc(symbol_table_entry *e);

void emit_instruction(instruction* t);
void expand_instruction(void);
unsigned nextinstructionlabel(void);


void generate_tcode(void);
void generate (vmopcode op, quad * quad);
void generate_relational(vmopcode op, quad* q);

void generate_ADD (quad*);
void generate_SUB (quad*);
void generate_MUL (quad*);
void generate_DIV (quad*);
void generate_MOD (quad*);
void generate_NEWTABLE (quad*);
void generate_TABLEGETELEM (quad*);
void generate_TABLESETELEM (quad*);
void generate_ASSIGN (quad*);
void generate_NOP (quad*);
void generate_JUMP (quad*);
void generate_IF_EQ (quad*);
void generate_IF_NOTEQ (quad*);
void generate_IF_GREATER (quad*);
void generate_IF_GREATEREQ (quad*);
void generate_LESS (quad*);
void generate_LESSEQ (quad*);
void generate_PARAM (quad*);
void generate_CALL (quad*);
void generate_GETRETVAL (quad*);
void generate_FUNCSTART (quad*);
void generate_RETURN (quad*);
void generate_FUNCEND (quad*);

const char* vmopcode_to_string(vmopcode op);

void print_instructions(FILE* f);
void write_binary_file(void);

#endif