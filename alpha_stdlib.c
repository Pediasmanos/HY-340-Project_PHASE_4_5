#include "vm.h"

extern unsigned char executionFinished;
extern unsigned top;
extern unsigned topsp;
extern unsigned totalActuals;

extern avm_memcell *stack;

library_func_t library_func_t_array[] = {
    libfunc_print,
    libfunc_input,
    libfunc_objectmemberkeys,
    libfunc_objecttotalmembers,
    libfunc_objectcopy,
    libfunc_totalarguments,
    libfunc_argument,
    libfunc_typeof,
    libfunc_strtonum,
    libfunc_sqrt,
    libfunc_cos,
    libfunc_sin
};

void libfunc_print() {
    unsigned n = avm_totalactuals();
    for(unsigned i = 0; i < n; ++i){
        char* s = avm_tostring(avm_getactual(i));
        printf("%s", s);
        free(s);
    }
    if(n != 0){
        printf("\n");
    }
}

void libfunc_input() {
    
}

void libfunc_objectmemberkeys() {
    
}

void libfunc_objecttotalmembers() {

}

void libfunc_objectcopy() {

}

void libfunc_totalarguments() {

}

void libfunc_argument() {

}

void libfunc_typeof() {

}

void libfunc_strtonum() {

}

void libfunc_sqrt() {

}

void libfunc_cos() {

}

void libfunc_sin() {

}

int get_libfunc_index(char * id){
    if(strcmp(id, "print") == 0)
        return 0;
    else if(strcmp(id, "input") == 0)
        return 1;
    else if(strcmp(id, "objectmemberkeys") == 0)
        return 2;
    else if(strcmp(id, "objecttotalmembers") == 0)
        return 3;
    else if(strcmp(id, "objectcopy") == 0)
        return 4;
    else if(strcmp(id, "totalarguments") == 0)
        return 5;
    else if(strcmp(id, "argument") == 0)
        return 6;
    else if(strcmp(id, "typeof") == 0)
        return 7;
    else if(strcmp(id, "strtonum") == 0)
        return 8;
    else if(strcmp(id, "sqrt") == 0)
        return 9;
    else if(strcmp(id, "cos") == 0)
        return 10;
    else if(strcmp(id, "sin") == 0)
        return 11;
    else
        return -1;
}

unsigned avm_totalactuals(void){
    return stack[topsp - 4].data.numVal;
}

avm_memcell* avm_getactual(unsigned i){
    assert(i < avm_totalactuals());
    return &stack[topsp - 5 - i];
}

library_func_t avm_getlibraryfunc(char * id){
    int index = get_libfunc_index(id);
    if(index == -1)
        return NULL;
    return library_func_t_array[index];
}

void avm_calllibfunc(char * id){
    library_func_t f = avm_getlibraryfunc(id);
    if(!f){
        fprintf(stderr, "AVM Runtime-error: Unsupported library function '%s' called!", id);   // print
        exit(1);
    }
    topsp = top;
    totalActuals = 0;
    (*f)();
    if(!executionFinished) {
        execute_funcexit((instruction*) 0);
    }
}

