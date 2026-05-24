#ifndef T_CODE_H
#define T_CODE_H

#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "quad.h"
#include "symtable.h"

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

unsigned consts_newstring(char* s);
unsigned consts_newnumber(double n);
unsigned libfuncs_newused(char *s);
unsigned userfuncs_newfunc(symbol_table_entry *e);

void emit_instruction(instruction* t);
void expand_instruction(void);
unsigned nextinstructionlabel(void);

#endif