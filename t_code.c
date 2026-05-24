#include "t_code.h"

double* numConsts = NULL;
unsigned totalNumConsts = 0;
unsigned numCapacity = 0;
char** stringConsts = NULL;
unsigned totalStringConsts = 0;
unsigned stringCapacity = 0;
char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;
unsigned libCapacity = 0;
userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;
unsigned userCapacity = 0;

void make_operand(expr *e, vmarg * arg) {
    switch (e->type) {
        case var_e:
        case tableitem_e:
        case arithexpr_e:
        case boolexpr_e:
        case newtable_e: {
            arg->val = e->sym->offset;
            switch (e->sym->space) {
                case programvar: arg->type = global_a; break;
                case functionlocal: arg->type = local_a; break;
                case formalarg: arg->type = formal_a; break;
                default: assert(0);
            }
        }
        case constbool_e: {
            arg->val = e->boolConst;
            arg->type = bool_a; 
            break;
        }
        case conststring_e: {
            arg->val = consts_newstring(e->strConst);
            arg->type = string_a;
            break;
        }
        case constnum_e: {
            arg->val = consts_newnumber(e->numConst);
            arg->type = number_a;
            break;
        }
        case nil_e: arg->type = nil_a; break;
        case programfunc_e: {
            arg->type = userfunc_a;
            arg->val = userfuncs_newfunc(e->sym);
            break;
        }
        case libraryfunc_e: {
            arg->type = libfunc_a;
            arg->val = libfuncs_newused(e->sym->name);
            break;
        }
       default: assert(0);
    }    
}

unsigned consts_newstring(char* s) {
    if (stringCapacity == 0) {
        stringConsts = malloc(8 * sizeof(char *));
        if (stringConsts == NULL) exit(1);
        stringCapacity = 8;
    }
    if (totalStringConsts >= stringCapacity) {
        unsigned newCapacity = stringCapacity * 2;
        char **temp = realloc(stringConsts, newCapacity);
        if (temp == NULL) exit(1);
        stringConsts = temp;
        stringCapacity = newCapacity;
    }
    for (int i = 0; i < totalStringConsts; i++) {
        if (strcmp(s, stringConsts[i]) == 0) {
            return i;
        }
    }
    stringConsts[totalStringConsts] = strdup(s);
    return totalStringConsts++;
}

unsigned consts_newnumber(double n) {
    if (numCapacity == 0) {
        numConsts = malloc(8*(sizeof(double)));
        if (numConsts == NULL) exit(1);
        numCapacity = 8;
    }
    if (totalNumConsts >= numCapacity) {
        unsigned newCapacity = numCapacity * 2;
        double *temp = realloc(numConsts, newCapacity);
        if (temp == NULL) exit(1);
        numConsts = temp;
        numCapacity = newCapacity;
    }
    for (int i = 0; i < totalNumConsts; i++) {
        if (n == numConsts[i]) {
            return i;
        }
    }
    numConsts[totalNumConsts] = n;
    return totalNumConsts++;
}

unsigned libfuncs_newused(char *s) {
    if (libCapacity == 0) {
        namedLibfuncs = malloc(8 * sizeof(char *));
        if (namedLibfuncs == NULL) exit(1);
        libCapacity = 8;
    }
    if (totalNamedLibfuncs >= libCapacity) {
        unsigned newCapacity = libCapacity * 2;
        char **temp = realloc(namedLibfuncs, newCapacity);
        if (temp == NULL) exit(1);
        namedLibfuncs = temp;
        libCapacity = newCapacity;
    }
    for(int i = 0; i < totalNamedLibfuncs; i++){
        if(strcmp(s, namedLibfuncs[i]) == 0){
            return i;
        }
    }
    namedLibfuncs[totalNamedLibfuncs] = strdup(s);
    return totalNamedLibfuncs++;    
}

unsigned userfuncs_newfunc(symbol_table_entry *e) {
    if (userCapacity == 0) {
        userFuncs = malloc(8 * sizeof(userfunc));
        if (userFuncs == NULL) exit(1);
        userCapacity = 8;
    }
    if (totalUserFuncs >= userCapacity) {
        unsigned newCapacity = userCapacity * 2;
        userfunc *temp = realloc(userFuncs, newCapacity);
        if (temp == NULL) exit(1);
        userFuncs = temp;
        userCapacity = newCapacity;
    }
    //to be fixed
    return 0;
}