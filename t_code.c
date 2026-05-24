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

instruction *t_instructions = (instruction *) 0;
unsigned totalInstructions = 0;
unsigned currInstruction = 0;
extern int yylineno;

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
            break;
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
    for (unsigned i = 0; i < totalStringConsts; i++) {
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
    for (unsigned i = 0; i < totalNumConsts; i++) {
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
    for(unsigned i = 0; i < totalNamedLibfuncs; i++){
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
    for (unsigned i = 0; i < totalUserFuncs; i++) {
        if (e->iaddress == userFuncs[i].address && e->totalLocals == userFuncs[i].localSize && (strcmp(e->name, userFuncs[i].id) ==0 )) {
            return i;
        }
    }
    userFuncs[totalUserFuncs].address = e->iaddress;  // iaddress anti gia taddress logw 1-1 sxesis icode-tcode stin ylopoihsh mas
    userFuncs[totalUserFuncs].localSize = e->totalLocals;   //maybe wrong...
    userFuncs[totalUserFuncs].id = strdup(e->name);
    return totalUserFuncs++;
}

/*-----------------------------------------------------------------------*/

void emit_instruction(instruction* t){
    if (currInstruction == totalInstructions) {
        expand_instruction();
    }
    instruction *i = t_instructions + currInstruction++;
    i->opcode = t->opcode;
    i->arg1 = t->arg1;
    i->arg2 = t->arg2;
    i->result = t->result;
    i->srcLine = t->srcLine;
}

void expand_instruction(void){
    assert(totalInstructions == currInstruction);
    instruction *i = (instruction *) malloc(NEW_SIZE_INSTR);
    if (!i) {
        fprintf(stderr, "instruction expand malloc failed\n");
        exit(1);
    }
    if (t_instructions) {
        memcpy(i, t_instructions, CURR_SIZE_INSTR);
        free(t_instructions);
    }
    t_instructions = i;
    totalInstructions += EXPAND_SIZE_INSTR;
}

unsigned nextinstructionlabel(void) {
    return currInstruction;
}