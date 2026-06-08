#include "vm.h"
#include <unistd.h>

extern unsigned char executionFinished;
extern unsigned top;
extern unsigned topsp;
extern unsigned totalActuals;
extern avm_memcell retval;

extern avm_memcell *stack;

extern unsigned programvarCount;

#define PI 3.14159265358979323846

#define INPUT_BUF_SIZE 1024
char input_buffer[INPUT_BUF_SIZE];

char * types[] = {
    "number",
    "string",
    "boolean",
    "table",
    "userfunction",
    "libraryfunction",
    "nil",
    "undefined"
};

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
    fflush(stdout);
    //if(n != 0){
        //printf("\n");
    //}
    avm_memcellclear(&retval);
}

void libfunc_input() {
    unsigned n = avm_totalactuals();
    if(n != 0){
        fprintf(stderr, "AVM Runtime-error: no argument expected in 'input'\n");
        executionFinished = 1;
        return;
    }
    avm_memcellclear(&retval);
    clearInputBuffer();
    ssize_t bytes_read = 0;
    bytes_read = read(STDIN_FILENO, input_buffer, sizeof(input_buffer) - 1);
    if (bytes_read < 0) {
        fprintf(stderr, "AVM Runtime-error: input read failed\n");
        executionFinished = 1;
        return;
    }

    input_buffer[bytes_read ] = '\0';

    size_t len = strlen(input_buffer);
    if (len > 0 && input_buffer[len - 1] == '\n') {
        input_buffer[len - 1] = '\0';
    }

    if(strcmp(input_buffer,"true") == 0){
        retval.type = bool_m;
        retval.data.boolVal = 1;
        return;
    }
    if(strcmp(input_buffer,"false") == 0){
        retval.type = bool_m;
        retval.data.boolVal = 0;
        return;
    }
    if (strcmp(input_buffer, "nil") == 0) {
        retval.type = nil_m;
        return;
    }

    char * eptr = NULL;
    errno = 0;
    double result = strtod(input_buffer, &eptr);
    if(result == 0){
        if (errno == ERANGE){
            executionFinished = 1;
            return;
        }
    }
    if (eptr != input_buffer && *eptr == '\0' ){
        retval.type = number_m;
        retval.data.numVal = result;
        return;
    }
    retval.type = string_m;
    retval.data.strVal = newStringConst(input_buffer);
    clearInputBuffer();
}
    

void libfunc_objectmemberkeys() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'objectmemberkeys'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != table_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'table' expected in 'objectmemberkeys'\n");
        executionFinished = 1;
        return;
    }
    avm_table* t = arg->data.tableVal;
    avm_table* new_table = avm_tablenew();
    
    unsigned i = 0;
    avm_table_bucket *tmp = t->allHead;
    avm_memcell *temp_key = (avm_memcell*)malloc(sizeof(avm_memcell));
    if(temp_key == NULL) exit(1);
    avm_memcell *temp_value = (avm_memcell*)malloc(sizeof(avm_memcell)); // edw mpainei to key to array
    if(temp_value == NULL) exit(1);
    while (tmp) {
        if (tmp->value.type == nil_m) {
            tmp = tmp->nextAll;
            continue;
        }
        temp_key->type = number_m;
        temp_key->data.numVal = i;
        if (tmp->key.type == number_m) {
            temp_value->type = number_m;
            temp_value->data.numVal = tmp->key.data.numVal;
        } else if (tmp->key.type == string_m) {
            temp_value->type = string_m;
            temp_value->data.strVal = tmp->key.data.strVal;
        }
        avm_tablesetelem(new_table, temp_key, temp_value);
        tmp = tmp->nextAll;
        i++;
    }
    free(temp_key);
    free(temp_value);
    avm_memcellclear(&retval);
    retval.type = table_m;
    retval.data.tableVal = new_table;
    avm_tableincrefcounter(new_table);
}

void libfunc_objecttotalmembers() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'objecttotalmembers'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != table_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'table' expected in 'objecttotalmembers'\n");
        executionFinished = 1;
        return;
    }
    int total = arg->data.tableVal->totalNum + arg->data.tableVal->totalStr - arg->data.tableVal->totalNil;
    avm_memcellclear(&retval);
    retval.type = number_m;
    retval.data.numVal = total;
}

void libfunc_objectcopy() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one arguments expected in 'objectcopy'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != table_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'table' expected in 'objectcopy'\n");
        executionFinished = 1;
        return; 
    }
    avm_table* t = arg->data.tableVal;
    avm_table* new_table = avm_tablenew();

    avm_table_bucket *tmp = t->allHead;
    avm_memcell *temp_key = (avm_memcell*)malloc(sizeof(avm_memcell));
    if(temp_key == NULL) exit(1);
    avm_memcell *temp_value = (avm_memcell*)malloc(sizeof(avm_memcell)); // edw mpainei to key to array
    if(temp_value == NULL) exit(1);
    while (tmp) {
        avm_stack_assign(temp_key, &tmp->key);
        avm_stack_assign(temp_value, &tmp->value);
        avm_tablesetelem(new_table, temp_key, temp_value);
        tmp = tmp->nextAll;
    }
    avm_memcellclear(temp_key);
    avm_memcellclear(temp_value);
    free(temp_key);
    free(temp_value);
    avm_memcellclear(&retval);
    retval.type = table_m;
    retval.data.tableVal = new_table;
    avm_tableincrefcounter(new_table);
}

void libfunc_totalarguments() {
    unsigned n = avm_totalactuals();
    if(n != 0){
        fprintf(stderr, "AVM Runtime-error: no arguments expected in 'totalarguments'\n");
        executionFinished = 1;
        return;
    }
    unsigned oldtopsp = stack[topsp - 1].data.numVal;
    avm_memcellclear(&retval);
    if(oldtopsp == programvarCount){
        retval.type = nil_m;
        return;
    }
    retval.type = number_m;
    retval.data.numVal = stack[oldtopsp - 4].data.numVal;
}

void libfunc_argument() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'argument'\n");
        executionFinished = 1;
        return;
    }
    unsigned oldtopsp = stack[topsp - 1].data.numVal;
    avm_memcellclear(&retval);
    if(oldtopsp == programvarCount){
        retval.type = nil_m;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != number_m) {
        fprintf(stderr, "AVM Runtime-error: argument of type 'number' expected in 'argument'\n");
        executionFinished = 1;
        return;
    }
    if(arg->data.numVal >= stack[oldtopsp - 4].data.numVal ){
        fprintf(stderr,"AVM Runtime-error: there are not that many arguments in this function\n");
        executionFinished = 1;
        return;
    }
    avm_stack_assign(&retval, &stack[oldtopsp - 5 - (unsigned)arg->data.numVal]);
}

void libfunc_typeof() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'typeof'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    assert(arg->type >= 0 && arg->type <= 7);
    avm_memcellclear(&retval);
    retval.type = string_m;
    retval.data.strVal = types[arg->type];
}

void libfunc_strtonum() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'strtonum'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != string_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'string' expected in 'strtonum'\n");
        executionFinished = 1;
        return; 
    }
    avm_memcellclear(&retval);
    char *eptr = NULL;
    errno = 0;
    double result = strtod(arg->data.strVal, &eptr);
    if(result == 0){
        if (errno == ERANGE){
            retval.type = nil_m;
            return;
        }
    }
    if(eptr == NULL || eptr == arg->data.strVal){
        retval.type = nil_m;
        return;
    }
    retval.type = number_m;
    retval.data.numVal = result;
}

void libfunc_sqrt() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'sqrt'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != number_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'number' expected in 'sqrt'\n");
        executionFinished = 1;
        return;
    }
    if(arg->data.numVal < 0){
        avm_memcellclear(&retval);
        retval.type = nil_m;
        return;
    }
    double result = sqrt(arg->data.numVal);
    avm_memcellclear(&retval);
    retval.type = number_m;
    retval.data.numVal = result;
}

void libfunc_cos() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'cos'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != number_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'number' expected in 'cos'\n");
        executionFinished = 1;
        return;
    }
    double rad = arg->data.numVal * PI / 180.0;
    double result = cos(rad);
    avm_memcellclear(&retval);
    retval.type = number_m;
    retval.data.numVal = result;
}

void libfunc_sin() {
    unsigned n = avm_totalactuals();
    if(n != 1){
        fprintf(stderr, "AVM Runtime-error: one argument expected in 'sin'\n");
        executionFinished = 1;
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if(arg->type != number_m){
        fprintf(stderr, "AVM Runtime-error: argument of type 'number' expected in 'sin'\n");
        executionFinished = 1;
        return;
    }
    double rad = arg->data.numVal * PI / 180.0;
    double result = sin(rad);
    avm_memcellclear(&retval);
    retval.type = number_m;
    retval.data.numVal = result;
}

void clearInputBuffer() {
    memset(input_buffer, 0, INPUT_BUF_SIZE);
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
        fprintf(stderr, "AVM Runtime-error: Unsupported library function '%s' called!\n", id);   // print
        exit(1);
    }
    topsp = top;
    totalActuals = 0;
    (*f)();
    if(!executionFinished) {
        execute_funcexit((instruction*) 0);
    }
}

