#include "vm.h"

unsigned programvarCount = 0;

double* numConsts = NULL;
unsigned totalNumConsts = 0;
char** stringConsts = NULL;
unsigned totalStringConsts = 0;
char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;
userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;

instruction *code = (instruction *) 0;
unsigned totalInstructions = 0;

avm_memcell *stack = NULL;
unsigned stack_size = 4096;

//unsigned globalmem = 1;
unsigned top = 0;
unsigned topsp = 0;
avm_memcell retval;
avm_memcell ax;
avm_memcell bx;
unsigned pc = 0;

unsigned char executionFinished = 0;

static void avm_initstack(void){
    stack = malloc(stack_size * sizeof(avm_memcell));
    if (stack == NULL) exit(1);
    for(unsigned i = 0; i < stack_size; i ++){
        AVM_WIPEOUT(stack[i]);
        stack[i].type = undef_m;
    }
    if (programvarCount != 0) {
        top = programvarCount;
        topsp = programvarCount;
    }
}

void resize_stack() {
    unsigned new_size = stack_size * 2;
    avm_memcell *temp = realloc(stack, new_size * sizeof(avm_memcell));
    if (temp == NULL) exit(1);
    stack_size = new_size;
    stack = temp;
}


avm_memcell *avm_translate_operand(vmarg * arg, avm_memcell * reg){            //   POTE KALESMA ME LABEL
    switch (arg->type){
    
        case global_a:
            assert(programvarCount != 0 && arg->val < programvarCount);
            return &stack[0 + arg->val];
        case local_a:
            return &stack[topsp + arg->val];  // me to kainourgio, meta apo eisagwgi args, localsize, return address, top, topsp
        case formal_a:
            return &stack[topsp - 5 - arg->val];    // me to kainourgio topsp kai prepei topsp - 5 - arg->val >= topsp -5 - n + 1
        case retval_a:
            return &retval;
        case number_a:
            reg->type = number_m;
            reg->data.numVal = numConsts[arg->val];
            return reg;
        case string_a:
            reg->type = string_m;
            reg->data.strVal = stringConsts[arg->val];
            return reg;
        case bool_a:
            reg->type = bool_m;
            reg->data.boolVal = arg->val;
            return reg;
        case nil_a:
            reg->type = nil_m;
            return reg;
        case userfunc_a:
            reg->type = userfunc_m;
            reg->data.funcVal = arg->val;
            return reg;
        case libfunc_a:
            reg->type = libfunc_m;
            reg->data.libfuncVal = namedLibfuncs[arg->val];
            return reg;
        default:
            assert(0);
    }
}


typedef void (*execute_func_t)(instruction*);

execute_func_t executeFuncs[] = {
    /*execute_assign,
    execute_add, 
    execute_sub, 
    execute_mul, 
    execute_div, 
    execute_mod,
    NULL,
    NULL,
    NULL,
    NULL,
    execute_jeq,
    execute_jne,
    execute_jle,
    execute_jge,
    execute_jlt,
    execute_jgt,
    execute_jump,
    execute_call,    
    execute_pusharg, 
    execute_funcenter,
    execute_funcexit,
    execute_newtable,
    execute_tablegetelem,
    execute_tablesetelem,
    execute_nop*/
};

void execute_cycle(void){
    if (executionFinished) {
        return;
    } 
    if (pc == totalInstructions) {
        executionFinished = 1;
        return;
    }
    assert(pc < totalInstructions);
    instruction* instr = code + pc;
    assert((instr->opcode >=0 && instr->opcode <=5) || (instr->opcode>= 10 && instr->opcode <= 24));
    unsigned oldPC = pc;
    (*executeFuncs[instr->opcode])(instr);
    if(pc == oldPC){
        ++pc;
    }
}

typedef double (*arithmetic_func_t)(double x, double y);
arithmetic_func_t arithmeticFuncs[] = {
    add_impl,
    sub_impl,
    mul_impl,
    div_impl,
    mod_impl
};

double add_impl(double x, double y) {
    return x + y;
}

double sub_impl(double x, double y) {
    return x - y;
}

double mul_impl(double x, double y) {
    return x * y;
}

double div_impl(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "AVM runtime-error: division by zero\n");
        exit(1);
    }
    return x / y;
}

double mod_impl(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "AVM runtime-error: division by zero\n");
        exit(1);
    }
    return ((int) x) % ((int) y);
}

/*
void execute_arithmetic(instruction * instr){
    avm_memcell * lv = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    avm_memcell * rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell * rv2 = avm_translate_operand(&instr->arg2, &bx);
    assert(lv && (&stack[0] <= lv && &stack[top] > lv || lv == &retval));
    assert(rv1 && rv2);
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand\n");
        executionFinished = 1;
        return;
    }
    arithmetic_func_t op = arithmeticFuncs[instr->opcode - add_v];
    avm_memcellclear(lv);
    lv->type = number_m;
    lv->data.numVal = (*op)(rv1->data.numVal, rv2->data.numVal);
}*/

/*-------------------------- Extra Helpers -----------------------------*/
void read_binary_file(char *exeName) {
    FILE *f = fopen(exeName, "rb");
    if (f == NULL) {
        fprintf(stderr, "AVM error: file %s not found\n", exeName);
        return;
    }
    //magic number
    unsigned magic_number;
    fread(&magic_number, sizeof(unsigned), 1, f);
    if (magic_number != 0x14470C35) {
        fprintf(stderr, "AVM error: not an alpha executable\n");
        fclose(f);
        return;
    }
    //program var count
    fread(&programvarCount, sizeof(unsigned), 1, f); 
    //string constants
    fread(&totalStringConsts, sizeof(unsigned), 1, f);
    if (totalStringConsts != 0) {
        stringConsts = malloc(totalStringConsts * sizeof(char *));
        if (stringConsts == NULL) exit(1);
    }
    for (unsigned i = 0; i < totalStringConsts; i++) {
        unsigned len = 0;
        fread(&len, sizeof(unsigned), 1, f);
        stringConsts[i] = malloc(len * sizeof(char));
        if (stringConsts[i] == NULL) exit(1);
        fread(stringConsts[i], sizeof(char), len, f);
    }
    //number constants
    fread(&totalNumConsts, sizeof(unsigned), 1, f);
    if (totalNumConsts != 0) {
        numConsts = malloc(totalNumConsts * sizeof(double));
        if (numConsts == NULL) exit(1);
    }
    for (unsigned i = 0; i < totalNumConsts; i++) {
        fread(&numConsts[i], sizeof(double), 1, f);
    }    
    //user funcs
    fread(&totalUserFuncs, sizeof(unsigned), 1, f);
    if(totalUserFuncs != 0){
        userFuncs = malloc(totalUserFuncs * sizeof(userfunc));
        if(userFuncs == NULL) exit(1);
    }
    for(unsigned i = 0; i < totalUserFuncs; i++){
        fread(&userFuncs[i].address, sizeof(unsigned), 1, f);
        fread(&userFuncs[i].localSize, sizeof(unsigned), 1, f);
        unsigned len = 0;
        fread(&len, sizeof(unsigned), 1, f);
        userFuncs[i].id = malloc(len * sizeof(char));
        if(userFuncs[i].id == NULL) exit(1);
        fread(userFuncs[i].id, sizeof(char), len, f);
    }
    //library funcs
    fread(&totalNamedLibfuncs, sizeof(unsigned), 1, f);
    if (totalNamedLibfuncs != 0) {
        namedLibfuncs = malloc(totalNamedLibfuncs * sizeof(char *));
        if(namedLibfuncs == NULL) exit(1);
    }
    for (unsigned i = 0; i < totalNamedLibfuncs; i++) {
        unsigned len = 0;
        fread(&len, sizeof(unsigned), 1, f);
        namedLibfuncs[i] = malloc(len * sizeof(char));
        if (namedLibfuncs[i] == NULL) exit(1);
        fread(namedLibfuncs[i], sizeof(char), len, f);
    }
    //instructions
    fread(&totalInstructions, sizeof(unsigned), 1, f);
    if (totalInstructions != 0) {
        code = malloc(totalInstructions * sizeof(instruction));
        if (code == NULL) exit(1);
    }
    for (unsigned i = 0; i < totalInstructions; i++) {

        unsigned char opcode = 0;
        fread(&opcode, sizeof(unsigned char), 1, f);
        code[i].opcode = opcode;

        unsigned char type = 0;
        fread(&type, sizeof(unsigned char), 1, f);
        code[i].result.type = type;
        fread(&code[i].result.val, sizeof(unsigned), 1, f);

        type = 0;
        fread(&type, sizeof(unsigned char), 1, f);
        code[i].arg1.type = type;
        fread(&code[i].arg1.val, sizeof(unsigned), 1, f);

        type = 0;
        fread(&type, sizeof(unsigned char), 1, f);
        code[i].arg2.type = type;
        fread(&code[i].arg2.val, sizeof(unsigned), 1, f);
    }
}

const char* vmopcode_to_string(vmopcode op){
    switch(op){
        case assign_v:       return "assign";

        case add_v:          return "add";
        case sub_v:          return "sub";
        case mul_v:          return "mul";
        case div_v:          return "div";
        case mod_v:          return "mod";
        case uminus_v:       return "uminus";

        case and_v:          return "and";
        case or_v:           return "or";
        case not_v:          return "not";

        case jeq_v:          return "jeq";
        case jne_v:          return "jne";
        case jle_v:          return "jle";
        case jge_v:          return "jge";
        case jlt_v:          return "jlt";
        case jgt_v:          return "jgt";

        case jump_v:         return "jump";

        case call_v:         return "call";
        case pusharg_v:      return "pusharg";
        //case getretval:      return "getretval";

        case funcenter_v:    return "funcenter";
        case funcexit_v:     return "funcexit";

        case newtable_v:     return "newtable";
        case tablegetelem_v: return "tablegetelem";
        case tablesetelem_v: return "tablesetelem";
        case nop_v:          return "nop";
        default:
            return "unknown";
    }
}

void print_arg(FILE* f, vmarg* arg){
    if(arg == NULL){
        fprintf(f, "%-10s ", " ");
        return; 
    }
    int len = snprintf(NULL, 0, "%d:%u", arg->type, arg->val);
    char* s = malloc(len + 1);
    if(s == NULL){
        fprintf(stderr, "print arg malloc failed\n");
        exit(1);
    }
    sprintf(s, "%d:%u", arg->type, arg->val);
    fprintf(f,"%-10s ", s);
    free(s);
}

void print_constants(FILE* f){
    fprintf(f, "\n                                String Constants\n");
    fprintf(f,"======================================================================================\n");
    for (unsigned i = 0; i < totalStringConsts; i++) {
        fprintf(f, "%u: %s\n", i, stringConsts[i]);
    }
    fprintf(f,"======================================================================================\n");
    
    fprintf(f, "\n                                Number Constants\n");
    fprintf(f,"======================================================================================\n");
    for (unsigned i = 0; i < totalNumConsts; i++) {
        fprintf(f, "%u: %g\n", i, numConsts[i]);
    }
    fprintf(f,"======================================================================================\n");
    fprintf(f, "\n                                User functions Constants\n");
    fprintf(f,"======================================================================================\n");
    for(unsigned i=0; i< totalUserFuncs; i++){
        fprintf(f, "%u: Address = %u, Local size = %u, id = %s\n", i, userFuncs[i].address, userFuncs[i].localSize, userFuncs[i].id);
    }
    fprintf(f,"======================================================================================\n");
    fprintf(f, "\n                               Library functions Constants\n");
    fprintf(f,"======================================================================================\n");
    for(unsigned i = 0; i < totalNamedLibfuncs; i ++){
        fprintf(f, "%u: %s\n", i, namedLibfuncs[i]);
    }
    fprintf(f,"======================================================================================\n");
    
    fprintf(f, "\n                                   Code Segment\n");
    fprintf(f,"\n%-8s %-15s %-10s %-10s %-10s \n",
    "instr#","opcode", "result", "arg1", "arg2");

    fprintf(f,"--------------------------------------------------------------------------------------\n");

    for(unsigned int i=0; i< totalInstructions; i++){
        int i_index_length = snprintf(NULL, 0, "%u:", i);
        char* i_index = malloc(i_index_length + 1);
        if(i_index == NULL){
            fprintf(stderr, "i_index malloc failed\n");
            exit(1);
        }
        sprintf(i_index, "%u:", i);
        fprintf(f,"%-8s ", i_index);
        free(i_index);
        
        fprintf(f,"%-15s ", vmopcode_to_string(code[i].opcode));

        print_arg(f, &code[i].result);

        print_arg(f, &code[i].arg1);
        
        print_arg(f, &code[i].arg2);

        fprintf(f,"\n");
    }

    fprintf(f,"\n--------------------------------------------------------------------------------------\n");
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "AVM error: no executable given\n");
        return 1;
    }
    char *exeName = argv[1];
    read_binary_file(exeName);
    print_constants(stdout);
    avm_initstack();
    return 0;
}