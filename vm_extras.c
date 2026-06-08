#include "vm.h"

extern double* numConsts;
extern unsigned totalNumConsts;
extern char** stringConsts;
extern unsigned totalStringConsts;
extern unsigned stringCapacity;
extern char** namedLibfuncs;
extern unsigned totalNamedLibfuncs;
extern userfunc* userFuncs;
extern unsigned totalUserFuncs;

extern unsigned programvarCount;

extern instruction *code;
extern unsigned totalInstructions;


unsigned char number_tobool(avm_memcell *m){
    return m->data.numVal != 0;
}

unsigned char string_tobool(avm_memcell *m){
    return m->data.strVal[0] != 0;
}

unsigned char bool_tobool(avm_memcell *m){
    return m->data.boolVal;
}

unsigned char table_tobool(avm_memcell *){
    return 1;
}

unsigned char userfunc_tobool(avm_memcell *){
    return 1;
}

unsigned char libfunc_tobool(avm_memcell *){
    return 1;
}

unsigned char nil_tobool(avm_memcell *){
    return 0;
}

unsigned char undef_tobool(avm_memcell *){
    assert(0);
    return 0;
}

typedef unsigned char (*tobool_func_t)(avm_memcell *m);
tobool_func_t toboolFuncs[] = {
    number_tobool,
    string_tobool,
    bool_tobool,
    table_tobool,
    userfunc_tobool,
    libfunc_tobool,
    nil_tobool,
    undef_tobool
};

unsigned char avm_tobool(avm_memcell * m){
    assert(m->type >= 0 && m->type < undef_m);
    return (*toboolFuncs[m->type])(m);
}

char *typeStrings[] = {
    "number",
    "string",
    "bool",
    "table",
    "userfunc",
    "libfunc",
    "nil",
    "undef"
};

unsigned char equalityDispatcher(avm_memcell* rv1, avm_memcell* rv2){
    switch(rv1->type) {
        case number_m:
            const double e = 1e-9;
            return (fabs(rv1->data.numVal - rv2->data.numVal) < e);
        case string_m:
            return strcmp(rv1->data.strVal, rv2->data.strVal) == 0;
        case table_m:
            return rv1->data.tableVal == rv2->data.tableVal;
        case userfunc_m:
            return rv1->data.funcVal == rv2->data.funcVal;
        case libfunc_m:
            return strcmp(rv1->data.libfuncVal, rv2->data.libfuncVal) == 0;
        default: assert(0);
    }
}

char * avm_tostring(avm_memcell *m){
    if (m == NULL) {
        return NULL;
    }
    int len = 0;
    char *s;
    switch(m->type) {
        case number_m:
            double intpart;
            char *format = malloc(5);
            if (format == NULL) exit(1);
            if (modf(m->data.numVal, &intpart) == 0) {
                strcpy(format, "%.0f");
            } else {
                strcpy(format, "%.3f");
            }
            len = snprintf(NULL, 0, format, m->data.numVal);
            s = malloc(len + 1);
            if(s == NULL){
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            sprintf(s, format, m->data.numVal);
            free(format);
            return s;
        case string_m:
            len = strlen(m->data.strVal);
            s = malloc(len + 1);
            if (s == NULL) {
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            strcpy(s, m->data.strVal);
            return s;
        case bool_m:
            s = malloc(6 * sizeof(char));
            if (s == NULL) {
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            if (m->data.boolVal) {
                strcpy(s, "true");
            } else {
                strcpy(s, "false");
            }
            return s;
        case table_m:
            int simpleArray = 1;
            int i = 0;
            avm_table_bucket *temp = m->data.tableVal->allHead;
            if(m->data.tableVal->totalStr == 0){
                while(temp){
                    /*if (temp->value.type == nil_m) {
                        temp = temp->nextAll;
                        continue;
                    }*/
                    if(temp->key.data.numVal != i){
                        simpleArray = 0;
                        break;
                    }
                    temp = temp->nextAll;
                    i++;
                }
            }else{
                simpleArray = 0;
            }
            if(simpleArray){
                char* tempStr;
                temp = m->data.tableVal->allHead;
                s = malloc(3 * sizeof(char));
                if (s == NULL) exit(1);
                strcpy(s, "[ ");
                while(temp){
                    //if (temp->value.type == nil_m) {
                       // temp = temp->nextAll;
                       // continue;
                    //}
                    tempStr = avm_tostring(&temp->value);
                    int newLen = strlen(s) + strlen(tempStr) + 3; 
                    s = realloc(s, newLen * sizeof(char));
                    if (s == NULL) {
                        fprintf(stderr, "avm to string realloc failed\n");
                        exit(1);
                    }         
                    if (temp != m->data.tableVal->allHead) {
                        strcat(s, ", ");
                    }
                    strcat(s, tempStr);
                    free(tempStr);
                    temp = temp->nextAll;
                }
                int finalLen = strlen(s) + 3;
                s = realloc(s, finalLen * sizeof(char));
                if (s == NULL) {
                    fprintf(stderr, "avm to string realloc failed\n");
                    exit(1);
                }
                strcat(s, " ]");
            }else{
                char* tempStr;
                temp = m->data.tableVal->allHead;
                s = malloc(3 * sizeof(char));
                if (s == NULL) exit(1);
                strcpy(s, "[ ");
                while(temp){
                    //if (temp->value.type == nil_m) {
                        //temp = temp->nextAll;
                        //continue;
                    //}
                    char *bucket = malloc(3 * sizeof(char));
                    if (bucket == NULL) {
                        fprintf(stderr, "avm to string malloc failed\n");
                        exit(1);
                    }
                    strcpy(bucket, "{ ");
                    tempStr = avm_tostring(&temp->key);
                    int newLen = strlen(bucket) + strlen(tempStr) + 4;
                    bucket = realloc(bucket, newLen * sizeof(char));
                    if (bucket == NULL) {
                        fprintf(stderr, "avm to string realloc failed\n");
                        exit(1);
                    }
                    strcat(bucket, tempStr);
                    free(tempStr);
                    strcat(bucket, " : ");
                    tempStr = avm_tostring(&temp->value);
                    newLen = strlen(bucket) + strlen(tempStr) + 3;
                    bucket = realloc(bucket, newLen * sizeof(char));
                    if (bucket == NULL) {
                        fprintf(stderr, "avm to string realloc failed\n");
                        exit(1);
                    }
                    strcat(bucket, tempStr);
                    free(tempStr);
                    strcat(bucket, " }");
                    
                    newLen = strlen(s) + strlen(bucket) + 3;
                    s = realloc(s, newLen * sizeof(char));
                    if (s == NULL) {
                        fprintf(stderr, "avm to string realloc failed\n");
                        exit(1);            
                    }
                    if (temp != m->data.tableVal->allHead) {
                        strcat(s, ", ");
                    }
                    strcat(s, bucket);
                    free(bucket);
                    temp = temp->nextAll;
                     
                }
                int finalLen = strlen(s) + 3;
                s = realloc(s, finalLen * sizeof(char));
                if (s == NULL) {
                    fprintf(stderr, "avm to string realloc failed\n");
                    exit(1);
                }
                strcat(s, " ]");                
            }
            return s;
        case userfunc_m:
            len = snprintf(NULL, 0, "user function -> %u", userFuncs[m->data.funcVal].address);
            s = malloc((len + 1) * sizeof(char));
            if(s == NULL){
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            sprintf(s, "user function -> %u", userFuncs[m->data.funcVal].address);
            return s;
        case libfunc_m:
            len = 19 + strlen(m->data.libfuncVal) + 1;
            s = malloc(len * sizeof(char));
            if (s == NULL) {
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            snprintf(s, len, "library function '%s'", m->data.libfuncVal);
            return s;
        case nil_m:
            s = malloc(4 * sizeof(char));
            if (s == NULL) {
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            strcpy(s, "nil");
            return s;
        case undef_m:
            s = malloc(10);
            if (s == NULL) {
                fprintf(stderr, "avm to string malloc failed\n");
                exit(1);
            }
            strcpy(s, "undefined");
            return s;
        default: assert(0);
    } 
}

void avm_stack_assign(avm_memcell *m, avm_memcell *arg){
    m->type = arg->type;
    switch (arg->type) {
        case number_m:
            m->data.numVal = arg->data.numVal;
            break;
        case string_m:
            m->data.strVal = arg->data.strVal;
            break;
        case bool_m:
            m->data.boolVal = arg->data.boolVal;
            break;
        case table_m:
            m->data.tableVal = arg->data.tableVal;
            avm_tableincrefcounter(m->data.tableVal);
            break;
        case userfunc_m:
            m->data.funcVal = arg->data.funcVal;
            break;
        case libfunc_m:
            m->data.libfuncVal = arg->data.libfuncVal;
            break;
        case nil_m:
            break;
        case undef_m:
            break;
        default: assert(0);
    }
}

unsigned hash_num(double num){
    return (unsigned)num % AVM_TABLE_HASHSIZE;
}

unsigned hash_str(char* str){
    unsigned int h = 5381;
    while (*str){
        h = h * 33  ^ (unsigned char)*str++;
    }
    return h % AVM_TABLE_HASHSIZE;
}

avm_table *avm_tablenew(void){
    avm_table * t = (avm_table *)malloc(sizeof(avm_table));
    if (t == NULL) exit(1);
    AVM_WIPEOUT(*t);
    t->refCounter = 0;
    t->totalStr = 0;
    t->totalNum = 0;
    t->totalNil = 0;
    t->allHead = NULL;
    t->allTail = NULL;
    avm_tablebucketsinit(t->numIndexed);
    avm_tablebucketsinit(t->strIndexed);
    //printf("New table\n");
    return t;
}

void avm_tablebucketsinit(avm_table_bucket **p) {
    for(unsigned i=0; i < AVM_TABLE_HASHSIZE; i++){
        p[i] = (avm_table_bucket*) 0;
    }
}

void avm_tablebucketsdestroy(avm_table_bucket **p){
    for(unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++){
        avm_table_bucket *b = p[i];
        while (b) {
            avm_table_bucket * del = b;
            b = b->next;
            avm_memcellclear(&del->key);
            avm_memcellclear(&del->value);
            free(del);
        }
        p[i] = (avm_table_bucket*) 0;
    }
}

void avm_tabledestroy(avm_table * t){
    avm_tablebucketsdestroy(t->numIndexed);
    avm_tablebucketsdestroy(t->strIndexed);
    free(t);
    //printf("Table destroyed\n");
}

avm_memcell *avm_tablegetelem(avm_table * t, avm_memcell * key){
    assert(t !=NULL && key !=NULL);
    if(key->type != number_m && key->type != string_m){
        fprintf(stderr, "AVM runtime error: invalid key type for table access\n");
        freeMemory();
        exit(1);
    }
    unsigned index = 0;
    avm_table_bucket *bucket = NULL;
    switch(key->type){
        case number_m:
            index = hash_num(key->data.numVal);
            bucket = t->numIndexed[index];
            while(bucket){
                if (bucket->key.data.numVal == key->data.numVal) {
                    return &bucket->value;
                }
                bucket = bucket->next;
            }
            return NULL;
        case string_m:
            index = hash_str(key->data.strVal);
            bucket = t->strIndexed[index];
            while(bucket){
                if (strcmp(bucket->key.data.strVal, key->data.strVal ) == 0) {
                    return &bucket->value;
                }
                bucket = bucket->next;
            }
            return NULL;
        case bool_m: // won't do (optional)
        case userfunc_m: // won't do (optional)
        case libfunc_m: // won't do (optional)
        case table_m: // won't do (optional)
        default:
            assert(0);
    }
}

void avm_tablesetelem(avm_table * t, avm_memcell * key, avm_memcell * value){
    assert(t !=NULL && key !=NULL && value !=NULL);
    if(key->type != number_m && key->type != string_m){
        fprintf(stderr, "AVM runtime error: invalid key type for table access\n");
        freeMemory();
        exit(1);
    }

    unsigned index = 0;
    avm_table_bucket *bucket = NULL;
    switch(key->type){
        case number_m:
            index = hash_num(key->data.numVal);
            bucket = t->numIndexed[index];
            while(bucket && bucket->key.data.numVal != key->data.numVal){
                bucket = bucket->next;
            }
            if(bucket){
                if (bucket->value.type == table_m) {
                    avm_tabledecrefcounter(bucket->value.data.tableVal);
                }
                if(value->type == nil_m && bucket->value.type != nil_m){
                    bucket->value.type = nil_m;
                    t->totalNil++;
                    return;
                }
                if(bucket->value.type == nil_m && value->type != nil_m){
                    t->totalNil--;
                }
                avm_stack_assign(&bucket->value, value);
            }else{
                if(value->type == nil_m){
                    t->totalNil++;
                }
                avm_table_bucket *new_bucket = (avm_table_bucket *)malloc(sizeof(avm_table_bucket));
                if(new_bucket == NULL) exit(1);
                AVM_WIPEOUT(*new_bucket);
                new_bucket->key.type = number_m;
                new_bucket->key.data.numVal = key->data.numVal;
                avm_stack_assign(&new_bucket->value, value);
                new_bucket->next = t->numIndexed[index];
                t->numIndexed[index] = new_bucket;
                t->totalNum++;
                new_bucket->nextAll = NULL;
                if(t->allHead == NULL){
                    t->allHead = new_bucket;
                    t->allTail = new_bucket;
                }else{
                    t->allTail->nextAll = new_bucket;
                    t->allTail = new_bucket;
                }
            }
            break;
        case string_m:
            index = hash_str(key->data.strVal);
            bucket = t->strIndexed[index];
            while(bucket && strcmp(bucket->key.data.strVal, key->data.strVal) != 0){
                bucket = bucket->next;
            }
            if(bucket){
                if (bucket->value.type == table_m) {
                    avm_tabledecrefcounter(bucket->value.data.tableVal);
                }
                if(value->type == nil_m && bucket->value.type != nil_m){
                    bucket->value.type = nil_m;
                    t->totalNil++;
                    return;
                }
                if(bucket->value.type == nil_m && value->type != nil_m){
                    t->totalNil--;
                }
                avm_stack_assign(&bucket->value, value);
            }else{
                if(value->type == nil_m){
                    t->totalNil++;
                }
                avm_table_bucket *new_bucket = (avm_table_bucket *)malloc(sizeof(avm_table_bucket));
                if(new_bucket == NULL) exit(1);
                AVM_WIPEOUT(*new_bucket);
                new_bucket->key.type = string_m;
                new_bucket->key.data.strVal = key->data.strVal;
                avm_stack_assign(&new_bucket->value, value);
                new_bucket->next = t->strIndexed[index];
                t->strIndexed[index] = new_bucket;
                t->totalStr++;
                new_bucket->nextAll = NULL;
                if(t->allHead == NULL){
                    t->allHead = new_bucket;
                    t->allTail = new_bucket;
                }else{
                    t->allTail->nextAll = new_bucket;
                    t->allTail = new_bucket;
                }
            }
            break;
        case bool_m:// won't do (optional)
        case userfunc_m:// won't do (optional)
        case libfunc_m:// won't do (optional)
        case table_m:// won't do (optional)
        default:
            assert(0);
    }
}

void avm_tableincrefcounter(avm_table *t) {
    (t->refCounter)++;
    //printf("Table ref counter increased to %u\n", t->refCounter);
}

void avm_tabledecrefcounter(avm_table *t) {
    assert(t->refCounter > 0);
    t->refCounter--;
    //printf("Table ref counter decreased to %u\n", t->refCounter);
    if (t->refCounter == 0) {
        avm_tabledestroy(t);
    }
}
/* for string capacity, for input libfunc, so string inputs can be stored in string constants*/
char *newStringConst(char* s) {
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
            return stringConsts[i];
        }
    }
    stringConsts[totalStringConsts] = strdup(s);
    return stringConsts[totalStringConsts++];
}

/*--------------------------- printing + binary file reading ---------------------------------------*/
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
        stringCapacity = totalStringConsts;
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
    fclose(f);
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

void debug_printing(unsigned pc, unsigned top, unsigned topsp, unsigned totalActuals, avm_memcell* stack){
    fprintf(stderr, "\n                                String Constants\n");
    fprintf(stderr,"======================================================================================\n");
    for (unsigned i = 0; i < totalStringConsts; i++) {
        fprintf(stderr, "%u: %s\n", i, stringConsts[i]);
    }
    fprintf(stderr,"======================================================================================\n");
    fprintf(stderr, "=======================================================\n");
    fprintf(stderr, "PC: %u\n", pc);
    fprintf(stderr, "Current instruction: %s\n", vmopcode_to_string(code[pc].opcode));
    fprintf(stderr, "Top: %u\n", top);
    fprintf(stderr, "TopSP: %u\n", topsp);
    fprintf(stderr, "Total actuals: %u\n", totalActuals);
    fprintf(stderr, "Stack:\n");
    for(unsigned i = 0; i < top; i++){
        fprintf(stderr, "%u: type = %s, ", i, typeStrings[stack[i].type]);
        switch (stack[i].type) {
            case number_m:
                fprintf(stderr, "value = %g", stack[i].data.numVal);
                break;
            case string_m:
                fprintf(stderr, "value = %s", stack[i].data.strVal);
                break;
            case bool_m:
                fprintf(stderr, "value = %s", stack[i].data.boolVal ? "true" : "false");
                break;
            case table_m:
                fprintf(stderr, "value = <table at %p>", (void*) stack[i].data.tableVal);
                break;
            case userfunc_m:
                fprintf(stderr, "value = userfunc#%u", stack[i].data.funcVal);
                break;
            case libfunc_m:
                fprintf(stderr, "value = %s", stack[i].data.libfuncVal);
                break;
            case nil_m:
                fprintf(stderr, "value = nil");
                break;
            case undef_m:
                fprintf(stderr, "value = undef");
                break;
            default:
                assert(0);
        }
        fprintf(stderr, "\n");
    }
}