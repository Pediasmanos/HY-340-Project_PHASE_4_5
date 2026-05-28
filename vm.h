#ifndef VM_H
#define VM_H

#include <stdio.h>
#include <stdlib.h>
#include "vac_files/t_code.h"

#define AVM_WIPEOUT(m) memset(&(m), 0, sizeof(m))

#define execute_add execute_arithmetic
#define execute_sub execute_arithmetic
#define execute_mul execute_arithmetic 
#define execute_div execute_arithmetic 
#define execute_mod execute_arithmetic 

enum avm_memcell_t {
    number_m = 0,
    string_m = 1,
    bool_m = 2,
    table_m = 3,
    userfunc_m = 4,
    libfunc_m = 5,
    nil_m = 6,
    undef_m = 7
};
typedef enum avm_memcell_t avm_memcell_t;

struct avm_table{
                        // to be checked
};
typedef struct avm_table avm_table;

struct avm_memcell {
    avm_memcell_t type;
    union {
        double numVal;
        char* strVal;
        unsigned char boolVal;
        avm_table* tableVal;
        unsigned funcVal;
        char* libfuncVal;
    } data;    
};
typedef struct avm_memcell avm_memcell;

void avm_initstack(void);
void resize_stack();
void avm_memcellclear(avm_memcell* m);
avm_memcell *avm_translate_operand(vmarg * arg, avm_memcell * reg);

void execute_cycle(void);

void execute_assign(instruction * instr);
double add_impl(double x, double y);
double sub_impl(double x, double y);
double mul_impl(double x, double y);
double div_impl(double x, double y);
double mod_impl(double x, double y);
void execute_arithmetic(instruction * instr);
void execute_jeq(instruction * instr);
void execute_jne(instruction * instr);
void execute_jle(instruction * instr);
void execute_jge(instruction * instr);
void execute_jlt(instruction * instr);
void execute_jgt(instruction * instr);
void execute_jump(instruction *instr);
void execute_call(instruction *instr);
void execute_pusharg(instruction* instr);
void execute_funcenter(instruction* instr);
void execute_funcexit(instruction* instr);
void execute_nop(instruction * instr);


//---------------- extras  for vm_extras.c ---------------
unsigned char number_tobool(avm_memcell *m);
unsigned char string_tobool(avm_memcell *m);
unsigned char bool_tobool(avm_memcell *m);
unsigned char table_tobool(avm_memcell *m);
unsigned char userfunc_tobool(avm_memcell *m);
unsigned char libfunc_tobool(avm_memcell *m);
unsigned char nil_tobool(avm_memcell *m);
unsigned char undef_tobool(avm_memcell *m);

unsigned char avm_tobool(avm_memcell * m);

unsigned char equalityDispatcher(avm_memcell* rv1, avm_memcell* rv2);

void avm_stack_assign(avm_memcell *m, avm_memcell *arg);

void read_binary_file(char *exeName);
const char* vmopcode_to_string(vmopcode op);
void print_arg(FILE* f, vmarg* arg);
void print_constants(FILE* f);

#endif
