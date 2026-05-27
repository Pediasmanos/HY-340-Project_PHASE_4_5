#include "vm.h"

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
    return 0;
}