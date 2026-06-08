#include "vm.h"

unsigned programvarCount = 0;

double* numConsts = NULL;
unsigned totalNumConsts = 0;
char** stringConsts = NULL;
unsigned totalStringConsts = 0;
unsigned stringCapacity = 0;
char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;
userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;

instruction *code = (instruction *) 0;
unsigned totalInstructions = 0;

avm_memcell *stack = NULL;
unsigned stack_size = 4096;

//---------- REGISTERS -------------
//unsigned globalmem = 1;
unsigned top = 0;
unsigned topsp = 0;
avm_memcell retval;
avm_memcell ax;
avm_memcell bx;
unsigned pc = 0;
//----------------------------------
unsigned char executionFinished = 0;
unsigned totalActuals = 0;


/* extern section*/
extern char* typeStrings[];
/*---------------*/

void avm_initstack(void){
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
    if (new_size > 8192) {
        fprintf(stderr, "AVM runtime error: stack overflow\n");
        freeMemory();
        exit(1);
    }
    avm_memcell *temp = realloc(stack, new_size * sizeof(avm_memcell));
    if (temp == NULL) exit(1);
    stack_size = new_size;
    stack = temp;
}

void avm_memcellclear(avm_memcell* m) {
    if (m == NULL) {
        return;
    }
    if (m->type == table_m) {
        avm_tabledecrefcounter(m->data.tableVal);
    }
    m->type = undef_m;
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
    execute_assign,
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
    execute_nop
};

void execute_cycle(void){
    if (executionFinished) {
        return;
    } 
    if (pc == totalInstructions) {
        executionFinished = 1;
        return;
    }
    //debug_printing(pc, top, topsp, totalActuals, stack);
    assert(pc < totalInstructions);
    instruction* instr = code + pc;
    assert((instr->opcode >=0 && instr->opcode <=5) || (instr->opcode>= 10 && instr->opcode <= 24));
    unsigned oldPC = pc;
    (*executeFuncs[instr->opcode])(instr);
    if(pc == oldPC){
        ++pc;
    }
}

void execute_assign(instruction * instr){
    avm_memcell * lv = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    assert(lv && ((&stack[0] <= lv && &stack[top] >= lv) || lv == &retval));
    if (instr->arg1.type == 0 && instr->arg1.val == 0) {
        avm_memcellclear(lv);
        lv->type = undef_m;
        return;
    }
    avm_memcell * rv = avm_translate_operand(&instr->arg1, &ax);
    assert(rv);
    avm_memcellclear(lv);
    lv->type = rv->type;
    switch(rv->type){
        case number_m:
            lv->data.numVal = rv->data.numVal;
            break;
        case string_m:
            lv->data.strVal = rv->data.strVal;
            break;
        case bool_m:
            lv->data.boolVal = rv->data.boolVal;
            break;
        case table_m:
            lv->data.tableVal = rv->data.tableVal;
            avm_tableincrefcounter(lv->data.tableVal);
            break;
        case userfunc_m:
            lv->data.funcVal = rv->data.funcVal;
            break;
        case libfunc_m:
            lv->data.libfuncVal = rv->data.libfuncVal;
            break;
        case nil_m:
            break;
        case undef_m:
            break;
        default: assert(0);            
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
        freeMemory();
        exit(1);
    }
    return x / y;
}

double mod_impl(double x, double y) {
    if (y == 0) {
        fprintf(stderr, "AVM runtime-error: modulo by zero\n");
        freeMemory();
        exit(1);
    }
    return ((int) x) % ((int) y);
}

void execute_arithmetic(instruction * instr){
    avm_memcell * lv = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    avm_memcell * rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell * rv2 = avm_translate_operand(&instr->arg2, &bx);
    assert(lv && ((&stack[0] <= lv && &stack[top] >= lv) || lv == &retval));
    assert(rv1 && rv2);
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand in arithmetic operation.\n");
        executionFinished = 1;
        return;
    }
    arithmetic_func_t op = arithmeticFuncs[instr->opcode - add_v];
    avm_memcellclear(lv);
    lv->type = number_m;
    lv->data.numVal = (*op)(rv1->data.numVal, rv2->data.numVal);
}

void execute_jeq(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell * rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell * rv2 = avm_translate_operand(&instr->arg2, &bx);
    assert(rv1 && rv2);
    
    unsigned char result = 0;
    if(rv1->type == undef_m || rv2->type == undef_m){
        fprintf(stderr, "AVM runtime error: undefined, in comparison (==).\n");
        executionFinished = 1;
        return;
    }else if(rv1->type == nil_m || rv2->type == nil_m){
        result = rv1->type == nil_m && rv2->type == nil_m;
    }else if (rv1->type == bool_m || rv2->type == bool_m){
        result = (avm_tobool(rv1) == avm_tobool(rv2));
    }else if (rv1->type != rv2->type){
        fprintf(stderr, "AVM runtime error: %s == %s is an illegal comparison\n", typeStrings[rv1->type], typeStrings[rv2->type]);
        executionFinished = 1;
        return;
    }else {
        result = equalityDispatcher(rv1, rv2);
    }
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jne(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell *rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell *rv2 = avm_translate_operand(&instr->arg2, &bx);
    assert(rv1 && rv2);

    unsigned char result = 0;
    if (rv1->type == undef_m || rv2->type == undef_m) {
        fprintf(stderr, "AVM runtime error: undefined, in comparison (!=) .\n");
        executionFinished = 1;
        return;
    } else if (rv1->type == nil_m || rv2->type == nil_m) {
        result = rv1->type == nil_m && rv2->type == nil_m;
    } else if (rv1->type == bool_m || rv2->type == bool_m) {
        result = (avm_tobool(rv1) == avm_tobool(rv2));
    } else if (rv1->type != rv2->type) {
        fprintf(stderr, "AVM runtime error: %s != %s is an illegal comparison\n", typeStrings[rv1->type], typeStrings[rv2->type]);
        executionFinished = 1;
        return;
    } else {
        result = equalityDispatcher(rv1, rv2);
    }
    result = !result;
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jle(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell *rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell *rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    unsigned char result = 0;
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand in comparison (<=) \n");
        executionFinished = 1;
        return;
    }
    result = rv1->data.numVal <= rv2->data.numVal;
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jge(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell *rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell *rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    unsigned char result = 0;
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand in comparison (>=) \n");
        executionFinished = 1;
        return;
    }
    result = rv1->data.numVal >= rv2->data.numVal;
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jlt(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell *rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell *rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    unsigned char result = 0;
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand in comparison (<) \n");
        executionFinished = 1;
        return;
    }
    result = rv1->data.numVal < rv2->data.numVal;
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jgt(instruction * instr){
    assert(instr->result.type == label_a);
    avm_memcell *rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell *rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    unsigned char result = 0;
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "AVM runtime error: not a number operand in comparison (>) \n");
        executionFinished = 1;
        return;
    }
    result = rv1->data.numVal > rv2->data.numVal;
    if (result) {
        pc = instr->result.val;
    }
}

void execute_jump(instruction * instr){
    assert(instr->result.type == label_a);
    pc = instr->result.val;
}

void execute_call(instruction *instr) {
    avm_memcell *arg = avm_translate_operand(&instr->arg1, &ax);
    if(arg->type != userfunc_m && arg->type != libfunc_m){
        fprintf(stderr, "AVM runtime error: attempted to call non-function\n");
        executionFinished = 1;
        return;
    }
    
    if (top + 4 >= stack_size) {
        resize_stack();
    }
    stack[top].type = number_m;
    stack[top].data.numVal = totalActuals;
    stack[top + 1].type = number_m;
    stack[top + 1].data.numVal = pc + 1;
    stack[top + 2].type = number_m;
    stack[top + 2].data.numVal = top - totalActuals;
    stack[top + 3].type = number_m;
    stack[top + 3].data.numVal = topsp;
    top += 4;
    //topsp = top;

    if (arg->type == userfunc_m) {
        pc = userFuncs[arg->data.funcVal].address;
        assert(pc < totalInstructions);
        assert(code[pc].opcode == funcenter_v);
    } else {
        avm_calllibfunc(arg->data.libfuncVal);
    }
}   

void execute_pusharg(instruction* instr){
    avm_memcell *arg = avm_translate_operand(&instr->arg1, &ax);
    if (top >= stack_size) {
        resize_stack();
    }
    avm_stack_assign(&stack[top], arg);
    totalActuals++;
    top++;
}

void execute_funcenter(instruction* instr){
    totalActuals = 0;
    avm_memcell *arg = avm_translate_operand(&instr->result, &ax);
    topsp = top;
    top += userFuncs[arg->data.funcVal].localSize;
}

void execute_funcexit(instruction*){
    unsigned oldTop = top;
    //restore
    top = stack[topsp - 2].data.numVal;
    pc = stack[topsp - 3].data.numVal;
    topsp = stack[topsp - 1].data.numVal;
    //clear
    while (oldTop-- > top) {
        avm_memcellclear(&stack[oldTop]);       //oldTop, is actually "new" top, of last function enter
    }
}

void execute_newtable(instruction *instr) {
    avm_memcell * lv = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    assert(lv && ((&stack[0] <= lv && &stack[top] >= lv) || lv == &retval));
    avm_memcellclear(lv);
    lv->type = table_m;
    lv->data.tableVal = avm_tablenew();
    avm_tableincrefcounter(lv->data.tableVal);
}

void execute_tablegetelem(instruction *instr) {
    avm_memcell * lv = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    avm_memcell * t = avm_translate_operand(&instr->arg1, (avm_memcell *) 0);
    avm_memcell * i = avm_translate_operand(&instr->arg2, &ax);

    assert(lv && ((&stack[0] <= lv && &stack[top] >= lv) || lv == &retval));
    assert(t && (&stack[0] <= t && &stack[top] >= t));
    assert(i);

    if(t->type != table_m){
        fprintf(stderr, "AVM runtime error: trying to access element of non-table.\n");
        executionFinished = 1;
        return;
    }
    avm_memcellclear(lv);
    lv->type = nil_m;
    avm_memcell * content = avm_tablegetelem(t->data.tableVal, i);
    if (content) {
        avm_stack_assign(lv, content);
    }
    /*else {
        char * is = avm_tostring(i);
        if(is != NULL){
            fprintf(stderr, "AVM runtime warning: no element with index %s found in table.\n", is);
            free(is);
        }
    }*/
}

void execute_tablesetelem(instruction *instr) {
    avm_memcell * t = avm_translate_operand(&instr->result, (avm_memcell *) 0);
    avm_memcell * i = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell * c = avm_translate_operand(&instr->arg2, &bx);

    assert(t && (&stack[0] <= t && &stack[top] >= t));
    assert(i && c);

    if(t->type != table_m){
        fprintf(stderr, "AVM runtime error: trying to access element of non-table.\n");
        executionFinished = 1;
        return;
    }
    avm_tablesetelem(t->data.tableVal, i, c);
}

void execute_nop(instruction *) {
    return;  //nothing
}

void freeMemory(void) {
    //numbers
    free(numConsts);
    //strings
    for (unsigned i = 0; i < totalStringConsts; i++) {
        free(stringConsts[i]);
    }
    free(stringConsts);
    //library functions
    for (unsigned i = 0; i < totalNamedLibfuncs; i++) {
        free(namedLibfuncs[i]);
    }
    free(namedLibfuncs);
    //user functions
    for (unsigned i = 0; i < totalUserFuncs; i++) {
        free(userFuncs[i].id);
    }
    free(userFuncs);
    //instructions
    free(code);
    //registers
    avm_memcellclear(&retval);
    avm_memcellclear(&ax);
    avm_memcellclear(&bx);
    //stack
    for (unsigned i = 0; i < stack_size; i++) {
        avm_memcellclear(&stack[i]);
    }
    free(stack);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "AVM error: no executable given\n");
        return 1;
    }
    char *exeName = argv[1];
    read_binary_file(exeName);
    //print_constants(stdout);
    avm_initstack();
    while (executionFinished == 0) {
        execute_cycle();
    }
    freeMemory();
    return 0;
}