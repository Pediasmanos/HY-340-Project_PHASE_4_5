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

static void avm_initstack(void);
avm_memcell *avm_translate_operand(vmarg * arg, avm_memcell * reg);

void execute_cycle(void);


double add_impl(double x, double y);
double sub_impl(double x, double y);
double mul_impl(double x, double y);
double div_impl(double x, double y);
double mod_impl(double x, double y);
//void execute_arithmetic(instruction * instr);

void read_binary_file(char *exeName);
const char* vmopcode_to_string(vmopcode op);
void print_arg(FILE* f, vmarg* arg);
void print_constants(FILE* f);
#endif
