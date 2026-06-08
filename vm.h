#ifndef VM_H
#define VM_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include "vac_files/t_code.h"

#define AVM_WIPEOUT(m) memset(&(m), 0, sizeof(m))

#define execute_add execute_arithmetic
#define execute_sub execute_arithmetic
#define execute_mul execute_arithmetic 
#define execute_div execute_arithmetic 
#define execute_mod execute_arithmetic 
#define AVM_TABLE_HASHSIZE 211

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

typedef struct avm_memcell avm_memcell;
typedef struct avm_table_bucket avm_table_bucket;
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

struct avm_table_bucket{
    avm_memcell key;
    avm_memcell value;
    struct avm_table_bucket* next;
    struct avm_table_bucket* nextAll;
};

struct avm_table{
    unsigned refCounter;
    avm_table_bucket * strIndexed[AVM_TABLE_HASHSIZE];
    avm_table_bucket * numIndexed[AVM_TABLE_HASHSIZE];
    avm_table_bucket * allHead;
    avm_table_bucket * allTail;

    //avm_table_bucket * boolIndexed[2];
    //avm_table_bucket * userfuncIndexed[AVM_TABLE_HASHSIZE];
    //avm_table_bucket * libfuncIndexed[AVM_TABLE_HASHSIZE];
    //avm_table_bucket * tableIndexed[AVM_TABLE_HASHSIZE];
    unsigned totalStr;
    unsigned totalNum;
    //unsigned totalBool;
    //unsigned totalUserfunc;
    //unsigned totalLibfunc;
    //unsigned totalTable;
    unsigned totalNil;
};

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
void execute_newtable(instruction* instr);
void execute_tablegetelem(instruction* instr);
void execute_tablesetelem(instruction* instr);
void execute_nop(instruction *);

//---------------- extras  for vm_extras.c ---------------
// heap
unsigned hash_num(double num);
unsigned hash_str(char* str);

avm_table *avm_tablenew(void);
void avm_tablebucketsinit(avm_table_bucket **p);

avm_memcell *avm_tablegetelem(avm_table * t, avm_memcell * key);
void avm_tablesetelem(avm_table * t, avm_memcell * key, avm_memcell * value);
void avm_tableincrefcounter(avm_table *t);
void avm_tabledecrefcounter(avm_table *t);

void avm_tablebucketsdestroy(avm_table_bucket **p);
void avm_tabledestroy(avm_table * t);
//-----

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

char * avm_tostring(avm_memcell *m);
void avm_stack_assign(avm_memcell *m, avm_memcell *arg);

char *newStringConst(char* s);
void read_binary_file(char *exeName);
const char* vmopcode_to_string(vmopcode op);
void print_arg(FILE* f, vmarg* arg);
void print_constants(FILE* f);
void debug_printing(unsigned pc, unsigned top, unsigned topsp, unsigned totalActuals, avm_memcell* stack);

void freeMemory(void);

/* For library functions*/ 
typedef void (* library_func_t)(void);
library_func_t avm_getlibraryfunc(char * id);
void avm_calllibfunc(char * id);
unsigned avm_totalactuals(void);
avm_memcell* avm_getactual(unsigned i);
void clearInputBuffer();
void libfunc_print();
void libfunc_input();
void libfunc_objectmemberkeys();
void libfunc_objecttotalmembers();
void libfunc_objectcopy();
void libfunc_totalarguments();
void libfunc_argument();
void libfunc_typeof();
void libfunc_strtonum();
void libfunc_sqrt();
void libfunc_cos();
void libfunc_sin();
#endif
