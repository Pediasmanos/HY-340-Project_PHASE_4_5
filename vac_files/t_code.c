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

extern unsigned currQuad;
extern quad *quads;

typedef void (*generator_func_t)(quad*);

generator_func_t generators[] = {
    generate_ASSIGN,
    generate_ADD, 
    generate_SUB, 
    generate_MUL, 
    generate_DIV, 
    generate_MOD,
    NULL,
    NULL,
    NULL,
    NULL,
    generate_IF_EQ,
    generate_IF_NOTEQ,
    generate_LESSEQ,
    generate_IF_GREATEREQ,
    generate_LESS,
    generate_IF_GREATER,
    generate_JUMP,
    generate_CALL,
    generate_PARAM,
    generate_RETURN,
    generate_GETRETVAL,
    generate_FUNCSTART,
    generate_FUNCEND,
    generate_NEWTABLE,
    generate_TABLEGETELEM,
    generate_TABLESETELEM,
    generate_NOP,
};

void make_operand(expr *e, vmarg * arg) {
    if (arg == NULL) {
        return;
    }
    if (e == NULL) {
        arg->type = 0;
        arg->val = 0;
        return;
    }
    switch (e->type) {
        case var_e:
        case tableitem_e:
        case arithexpr_e:
        case boolexpr_e:
        case assignexpr_e:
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

void make_numberoperand(vmarg *arg, double val) {
    arg->val = consts_newnumber(val);
    arg->type = number_a;
}

void make_booloperand(vmarg * arg, unsigned val) {
    arg->val = val;
    arg->type = bool_a;
}

void make_retvaloperand(vmarg *arg) {
    arg->type = retval_a;
    arg->val = 0;                                                                          //  to be checked later..
}

unsigned consts_newstring(char* s) {
    if (stringCapacity == 0) {
        stringConsts = malloc(8 * sizeof(char *));
        if (stringConsts == NULL) exit(1);
        stringCapacity = 8;
    }
    if (totalStringConsts >= stringCapacity) {
        unsigned newCapacity = stringCapacity * 2;
        char **temp = realloc(stringConsts, newCapacity * sizeof(char *));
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
        double *temp = realloc(numConsts, newCapacity * sizeof(double));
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
        char **temp = realloc(namedLibfuncs, newCapacity * sizeof(char *));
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
        userfunc *temp = realloc(userFuncs, newCapacity * sizeof(userfunc));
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

/*-----------------------------------------------------------*/
void generate_tcode(void){
    for(unsigned i = 0; i < currQuad; ++i){
        (*generators[quads[i].op])(quads + i);
    }
}

void generate (vmopcode op, quad * quad) {
    instruction *t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = op;
    make_operand(quad->arg1, &t->arg1);
    make_operand(quad->arg2, &t->arg2);
    make_operand(quad->result, &t->result);
    //quad->taddress = nextinstructionlabel();     need to check later 
    t->srcLine = quad->line;
    emit_instruction(t);
}

void generate_relational(vmopcode op, quad *q) {
    instruction *t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = op;
    make_operand(q->arg1, &t->arg1);
    make_operand(q->arg2, &t->arg2);
    t->result.type = label_a;
    t->result.val = q->label;
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_ASSIGN (quad *q) {
    generate(assign_v, q);
}

void generate_ADD (quad *q) {
    generate(add_v, q);
}

void generate_SUB (quad *q) {
    generate(sub_v, q);
}

void generate_MUL (quad *q) {
    generate(mul_v, q);
}

void generate_DIV (quad *q) {
    generate(div_v, q);
}

void generate_MOD (quad *q) {
    generate(mod_v, q);
}

void generate_IF_EQ (quad *q) {
    generate_relational(jeq_v, q);
}

void generate_IF_NOTEQ (quad *q) {
    generate_relational(jne_v, q);
}

void generate_LESSEQ (quad *q) {
    generate_relational(jle_v, q);
}

void generate_IF_GREATEREQ (quad* q) {
    generate_relational(jge_v, q);
}

void generate_LESS (quad* q) {
    generate_relational(jlt_v, q);
}

void generate_IF_GREATER (quad* q) {
    generate_relational(jgt_v, q);
}

void generate_JUMP (quad* q) {
    generate_relational(jump_v, q);
}

void generate_CALL (quad* q) {
    instruction * t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = call_v;
    make_operand(q->arg1, &t->arg1);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_PARAM (quad* q) {
    instruction* t = malloc(sizeof(instruction));
    if(t== NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = pusharg_v;
    make_operand(q->arg1, &t->arg1);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_RETURN (quad* q) {
    instruction * t = malloc(sizeof(instruction));
    if(t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode =  assign_v;
    make_retvaloperand(&t->result);
    make_operand(q->result, &t->arg1);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_GETRETVAL (quad* q) {
    instruction *t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = assign_v;
    make_operand(q->result, &t->result);
    make_retvaloperand(&t->arg1);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_FUNCSTART (quad* q) {
    symbol_table_entry * f = q->result->sym;
    userfuncs_newfunc(f);
    instruction * t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = funcenter_v;
    make_operand(q->result, &t->result);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_FUNCEND (quad * q) {
    instruction * t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = funcexit_v;
    make_operand(q->result, &t->result);
    t->srcLine = q->line;
    emit_instruction(t);
}

void generate_NEWTABLE (quad* q) {
    generate(newtable_v, q);
}

void generate_TABLEGETELEM (quad* q) {
    generate(tablegetelem_v,q);
}

void generate_TABLESETELEM (quad* q) {
    generate(tablesetelem_v, q);
}

void generate_NOP (quad *) {
    instruction * t = malloc(sizeof(instruction));
    if (t == NULL) exit(1);
    memset(t, 0, sizeof(instruction));
    t->opcode = nop_v;
    emit_instruction(t);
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

void print_instructions(FILE* f){
    fprintf(f, "\n                                Strings table\n");
    fprintf(f,"======================================================================================\n");
    for (unsigned i = 0; i < totalStringConsts; i++) {
        fprintf(f, "%u: %s\n", i, stringConsts[i]);
    }
    fprintf(f,"======================================================================================\n");
    
    fprintf(f, "\n                                Numbers table\n");
    fprintf(f,"======================================================================================\n");
    for (unsigned i = 0; i < totalNumConsts; i++) {
        fprintf(f, "%u: %g\n", i, numConsts[i]);
    }
    fprintf(f,"======================================================================================\n");
    fprintf(f, "\n                                User functions table\n");
    fprintf(f,"======================================================================================\n");
    for(unsigned i=0; i< totalUserFuncs; i++){
        fprintf(f, "%u: Address = %u, Local size = %u, id = %s\n", i, userFuncs[i].address, userFuncs[i].localSize, userFuncs[i].id);
    }
    fprintf(f,"======================================================================================\n");
    fprintf(f, "\n                               Library functions table\n");
    fprintf(f,"======================================================================================\n");
    for(unsigned i = 0; i < totalNamedLibfuncs; i ++){
        fprintf(f, "%u: %s\n", i, namedLibfuncs[i]);
    }
    fprintf(f,"======================================================================================\n");
    
    fprintf(f, "\n                                   Instructions\n");
    fprintf(f,"\n%-8s %-15s %-10s %-10s %-10s %-10s \n",
    "instr#","opcode", "result", "arg1", "arg2", "srcLine");

    fprintf(f,"--------------------------------------------------------------------------------------\n");

    for(unsigned int i=0; i< currInstruction; i++){
        int i_index_length = snprintf(NULL, 0, "%u:", i);
        char* i_index = malloc(i_index_length + 1);
        if(i_index == NULL){
            fprintf(stderr, "i_index malloc failed\n");
            exit(1);
        }
        sprintf(i_index, "%u:", i);
        fprintf(f,"%-8s ", i_index);
        free(i_index);
        
        fprintf(f,"%-15s ", vmopcode_to_string(t_instructions[i].opcode));

        print_arg(f, &t_instructions[i].result);

        print_arg(f, &t_instructions[i].arg1);
        
        print_arg(f, &t_instructions[i].arg2);

        fprintf(f, "%-10u ", t_instructions[i].srcLine);
        fprintf(f,"\n");
    }

    fprintf(f,"\n--------------------------------------------------------------------------------------\n");
}



/*----------------------------------------------- BINARY FILE SECTION ---------------------------------------------------*/


void write_binary_file(void){
    FILE *f = fopen("a.abc", "wb");
    if (f == NULL) {
        fprintf(stderr, "Error: binary file fopen failed\n");
        return;
    }
    //magic number
    unsigned magic_number = 0x14470C35;
    fwrite(&magic_number, sizeof(unsigned), 1, f);
    //program var count
    assert(currscopespace() == 0);
    unsigned counter = currscopeoffset();
    fwrite(&counter, sizeof(unsigned), 1, f);
    //strings array
    fwrite(&totalStringConsts, sizeof(unsigned), 1, f);
    for (unsigned i = 0; i < totalStringConsts; i++){
        unsigned len = strlen(stringConsts[i]) + 1;
        fwrite(&len, sizeof(unsigned), 1, f);
        fwrite(stringConsts[i], sizeof(char), len, f);
    }
    //number array
    fwrite(&totalNumConsts, sizeof(unsigned), 1, f);
    for(unsigned i = 0; i < totalNumConsts; i++){
        fwrite(&numConsts[i], sizeof(double), 1, f);
    }
    //user funcs
    fwrite(&totalUserFuncs, sizeof(unsigned), 1, f);
    for (unsigned i = 0; i < totalUserFuncs; i++) {
        fwrite(&userFuncs[i].address, sizeof(unsigned), 1, f);
        fwrite(&userFuncs[i].localSize, sizeof(unsigned), 1, f);
        unsigned len = strlen(userFuncs[i].id) + 1;
        fwrite(&len, sizeof(unsigned), 1, f);
        fwrite(userFuncs[i].id, sizeof(char), len, f);
    }
    //lib functions
    fwrite(&totalNamedLibfuncs, sizeof(unsigned), 1, f);
    for(unsigned i = 0; i < totalNamedLibfuncs; i++){
        unsigned len = strlen(namedLibfuncs[i]) + 1;
        fwrite(&len, sizeof(unsigned), 1, f);
        fwrite(namedLibfuncs[i], sizeof(char), len, f);
    }
    //instructions
    fwrite(&currInstruction, sizeof(unsigned), 1, f);
    for(unsigned i = 0; i< currInstruction; i++){

        unsigned char opcode = t_instructions[i].opcode;
        fwrite(&opcode, sizeof(unsigned char), 1, f);

        unsigned char type = t_instructions[i].result.type;
        fwrite(&type, sizeof(unsigned char), 1, f);
        fwrite(&t_instructions[i].result.val, sizeof(unsigned), 1, f);

        type = t_instructions[i].arg1.type;
        fwrite(&type, sizeof(unsigned char), 1, f);
        fwrite(&t_instructions[i].arg1.val, sizeof(unsigned), 1, f);

        type = t_instructions[i].arg2.type;
        fwrite(&type, sizeof(unsigned char), 1, f);
        fwrite(&t_instructions[i].arg2.val, sizeof(unsigned), 1, f);
        
    }
    
    fclose(f);
}