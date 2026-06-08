#include "quad.h"

quad *quads = (quad*) 0;

unsigned total = 0;
unsigned currQuad = 0;
extern int scope_level;
extern int yylineno;
int tempcounter = 0;
int maxtemp = 0;
extern return_label * return_list_head;

struct lc_stack_t *lcs_top = NULL;
struct lc_stack_t *lcs_bottom = NULL;

void expand(void){
    assert(total==currQuad);
    quad* p = (quad*) malloc(NEW_SIZE);
    if(!p){
        fprintf(stderr,"expand malloc error\n");
        exit(1);
    }
    if(quads){
        memcpy(p, quads, CURR_SIZE);
        free(quads);
    }
    quads = p;
    total+= EXPAND_SIZE;
}

void emit(iopcode op, expr *arg1, expr *arg2, expr *result, unsigned label, unsigned line) {
    if (currQuad == total) {
        expand();
    }
    quad *p = quads + currQuad++;
    p->op = op;
    p->arg1 = arg1;
    p->arg2 = arg2;
    p->result = result;
    p->label = label;
    p->line = line;
}

expr *newexpr(expr_t t) {
    expr *e = (expr *) malloc(sizeof(expr));
    if (e == NULL) {
        fprintf(stderr, "newexpr malloc failed\n");
        exit(1);
    }
    memset(e, 0, sizeof(expr));
    e->truelist = EMPTYLIST;
    e->falselist = EMPTYLIST;
    e->type = t;
    return e;
}

expr *newexpr_conststring(char *s) {
    expr *e = newexpr(conststring_e);
    e->strConst = strdup(s);
    return e;
}

expr *newexpr_constnum(double num) {
    expr *e = newexpr(constnum_e);
    e->numConst = num;
    return e;
}

expr *newexpr_constbool(unsigned int b) {
    expr *e = newexpr(constbool_e);
    e->boolConst = !!b;
    return e;
}

expr *newexpr_nil(void){
    return newexpr(nil_e);
}

expr* lvalue_expr(symbol_table_entry* sym){
    //if (sym == NULL) {
      //  return NULL;
    //}
    expr* e = (expr*)malloc(sizeof(expr));
    memset(e,0, sizeof(expr));

    e->next = (expr*)0;
    e->sym = sym;
    e->truelist = EMPTYLIST;
    e->falselist = EMPTYLIST;
    if (sym == NULL) {
        e->type = var_e;
        return e;
    }
    switch(sym->type){
        case LIBRARYFUNC : e->type = libraryfunc_e; break;
        case USERFUNC : e->type = programfunc_e; break;
        case GLOBALVAR : e->type = var_e; break;
        case LOCALVAR : e-> type = var_e; break;
        case FORMALARG : e->type = var_e; break;
        default: assert(0);
    }
    return e;
}

expr *emit_iftableitem(expr *e) {
    if (e->type != tableitem_e) {
        return e;
    } else {
        expr *result = newexpr(var_e);
        result->sym = newtemp();
        emit(Q_TABLEGETELEM, e, e->index, result, 0, yylineno);
        return result;
    }
}

expr* member_item (expr* lv, char* name){
    lv = emit_iftableitem(lv);
    expr * ti = newexpr(tableitem_e);
    ti->sym = lv->sym;
    ti->index = newexpr_conststring(name);
    return ti;
}

expr *make_call(expr *lv, expr *reversed_elist) {
    expr *func = emit_iftableitem(lv);
    while (reversed_elist) {
        emit(Q_PARAM, reversed_elist, NULL, NULL, 0, yylineno);
        reversed_elist = reversed_elist->next;
    }
    emit(Q_CALL, func, NULL, NULL, 0, yylineno);
    expr *result = newexpr(var_e);
    result->sym = newtemp();
    emit(Q_GETRETVAL, NULL, NULL, result, 0, yylineno);
    return result;
}

unsigned nextquadlabel(void){
    return currQuad;
}

void patchlabel(unsigned quadNo, unsigned label){
    assert(quadNo < currQuad && !quads[quadNo].label);
    quads[quadNo].label = label;
}

/*temp variables*/
void resettemp(void) {
    tempcounter = 0;
}

char * newtempname(void) {
    int tempname_length = snprintf(NULL, 0, "_t%d", tempcounter);
    char* tempname = malloc(tempname_length + 1);
    if(tempname == NULL){
        fprintf(stderr, "newtempname malloc failed\n");
        exit(1);
    }
    sprintf(tempname, "_t%d", tempcounter);
    tempcounter++;
    maxtemp++;
    return tempname;
}

symbol_table_entry *newtemp(void) {
    char *name = newtempname();
    symbol_table_entry* symbol = list_lookup(name, scope_level);
    if (!symbol) {
        symbol = symtable_insert(name, LOCALVAR, yylineno, scope_level);  // ola ta temp local vars
        symbol->space = currscopespace();
        symbol->offset = currscopeoffset();
        inccurrscopeoffset();
    }
    free(name);
    return symbol;
}

unsigned int istempname (char* s) {
    return *s == '_';
}

unsigned int istempexpr (expr* e) {
    return e->sym && istempname(e->sym->name);
}

expr * add_to_reversed_list(expr *reversed_elist, expr **reversed_elist_tail, expr *node){
    node->next = reversed_elist;
    if (*reversed_elist_tail && reversed_elist) {
        reversed_elist->prev = node;  
    } else {
        *reversed_elist_tail = node;
    }
    node->prev = NULL;
    reversed_elist = node;
    return reversed_elist;
}

void free_reversed_list(expr *reversed_elist){
    while(reversed_elist){
        expr* temp = reversed_elist;
        reversed_elist = reversed_elist->next;
        free(temp);
    }
}

void check_for_resize(expr ***head, expr ***tail, int count, int *max_size){
    if(count >= *max_size){
        int new_size = *max_size * 2;
        expr **tempHead = realloc(*head, new_size *(sizeof(expr *)));
        expr **tempTail = realloc(*tail, new_size * (sizeof(expr *)));
        if(tempHead == NULL || tempTail == NULL) exit(1);
        *head = tempHead;
        *tail = tempTail;
        *max_size = new_size; 
    }
}

int isArithExpr(expr * e) {
    if (e->type == programfunc_e ||
        e->type == libraryfunc_e || 
        e->type == boolexpr_e || 
        e->type == newtable_e || 
        e->type == constbool_e || 
        e->type == conststring_e || 
        e->type == nil_e) {
            return 0;
    }
    return 1;
}

unsigned newlist(unsigned i) {
    assert( i < currQuad);
    quads[i].label = EMPTYLIST;
    return i;
}

unsigned mergelist(unsigned l1, unsigned l2) {
    if (l1 == EMPTYLIST) {
        return l2;
    }
    if (l2 == EMPTYLIST) {
        return l1;
    }
    unsigned i = l1;
    while (quads[i].label != EMPTYLIST) {
        i = quads[i].label;
    }
    quads[i].label = l2;
    return l1;
}

void patchlist (unsigned list, unsigned label) {
    while (list != EMPTYLIST) {
        unsigned next = quads[list].label;
        quads[list].label = label;
        list = next;
    }
}

expr* bool_check_expr(expr* e){
    if (e == NULL || (e->truelist == EMPTYLIST && e->falselist == EMPTYLIST)/* || e->type == constbool_e*/) {
        return e;
    }
    expr* result = newexpr(boolexpr_e);
    result->sym = newtemp();
    patchlist(e->truelist, nextquadlabel());
    patchlist(e->falselist, nextquadlabel() + 2);
    emit(Q_ASSIGN, newexpr_constbool(1), NULL, result, 0, yylineno);
    emit(Q_JUMP, NULL, NULL, NULL, nextquadlabel() + 2, yylineno);
    emit(Q_ASSIGN, newexpr_constbool(0), NULL, result, 0, yylineno);

    return result;
}


void make_stmt (stmt_t* s){
    s->breakList = s->contList = EMPTYLIST; 
}

void push_loopcounter(void){
    struct lc_stack_t *new = malloc(sizeof(struct lc_stack_t));
    if (new == NULL) exit(1);
    new->counter = 0;
    new->next = lcs_top;
    lcs_top = new;
    if (lcs_bottom == NULL) {
        lcs_bottom = new;
    }
}

void pop_loopcounter(void){
    if(lcs_top == NULL){
        fprintf(stderr, "loop stack empty\n");
        exit(1);
    }
    struct lc_stack_t *tmp = lcs_top;
    lcs_top = lcs_top->next;
    if(lcs_top == NULL){
        lcs_bottom = NULL;
    }
    free(tmp);
}


void push_return_list(unsigned label, int return_num){
    return_label * new = malloc(sizeof(return_label));
    if(new == NULL) exit(1);
    new->label = label;
    new->return_num = return_num;
    new->next = return_list_head;
    return_list_head = new;
}

void pop_return_list(void){
    if(return_list_head == NULL){
        fprintf(stderr, "func list empty.\n");
        exit(1);
    }
    return_label * tmp = return_list_head;
    return_list_head = return_list_head->next;
    free(tmp);
}


/*prints*/
const char* iopcode_to_string(iopcode op){
    switch(op){
        case Q_ASSIGN:       return "assign";

        case Q_ADD:          return "add";
        case Q_SUB:          return "sub";
        case Q_MUL:          return "mul";
        case Q_DIV:          return "div";
        case Q_MOD:          return "mod";
        case Q_UMINUS:       return "uminus";

        case Q_AND:          return "and";
        case Q_OR:           return "or";
        case Q_NOT:          return "not";

        case Q_IF_EQ:        return "if_eq";
        case Q_IF_NOTEQ:     return "if_noteq";
        case Q_IF_LESSEQ:    return "if_lesseq";
        case Q_IF_GREATEREQ: return "if_greatereq";
        case Q_IF_LESS:      return "if_less";
        case Q_IF_GREATER:   return "if_greater";

        case Q_JUMP:         return "jump";

        case Q_CALL:         return "call";
        case Q_PARAM:        return "param";
        case Q_RETURN:       return "return";
        case Q_GETRETVAL:    return "getretval";

        case Q_FUNCSTART:    return "funcstart";
        case Q_FUNCEND:      return "funcend";

        case Q_TABLECREATE:  return "tablecreate";
        case Q_TABLEGETELEM: return "tablegetelem";
        case Q_TABLESETELEM: return "tablesetelem";

        default:
            return "unknown";
    }
}

void print_expression(FILE* f, expr* e){
    if(e == NULL){
        fprintf(f, "%-15s ", " ");
        return; 
    }
    if (e->sym != NULL && e->sym->name != NULL && istempname(e->sym->name)) {
        fprintf(f,"%-15s ", e->sym->name);
        return;
    }
    switch (e->type) {
        case var_e:
        case tableitem_e:
        case programfunc_e:
        case libraryfunc_e:
        case arithexpr_e:
        case boolexpr_e:
        case assignexpr_e:
        case newtable_e: 
            if(e->sym){
                fprintf(f,"%-15s ", e->sym->name);
            }else{
                fprintf(f,"%-15s ", " ");
            }
            break;

        case constnum_e: fprintf(f,"%-15g ", e->numConst); break;

        case constbool_e: fprintf(f, "%-15s ", e->boolConst? "\'true\'": "\'false\'"); break;

        case conststring_e:
            int str_length = snprintf(NULL, 0, "\"%s\"", e->strConst);
            char* str = malloc(str_length + 1);
            if(str == NULL){
                fprintf(stderr, "str malloc failed\n");
                exit(1);
            }
            sprintf(str, "\"%s\"", e->strConst);
            fprintf(f,"%-15s ", str);
            free(str);
            break;

        case nil_e: fprintf(f,"%-15s ", "nil"); break;
        default: fprintf(f,"%-15s ", " ");                                           // FOR NOW!!
    
    }
}

void print_quads(FILE* f){
    fprintf(f,"\n%-8s %-15s %-15s %-15s %-15s %-10s \n",
    "quad#","opcode", "result", "arg1", "arg2", "label");

    fprintf(f,"-------------------------------------------------------------------------------\n");

    for(unsigned int i=0; i< currQuad; i++){
        int quad_index_length = snprintf(NULL, 0, "%u:", i+1);
        char* q_index = malloc(quad_index_length + 1);
        if(q_index == NULL){
            fprintf(stderr, "q_index malloc failed\n");
            exit(1);
        }
        sprintf(q_index, "%u:", i+1);
        fprintf(f,"%-8s ", q_index);
        free(q_index);
        
        fprintf(f,"%-15s ", iopcode_to_string(quads[i].op));

        print_expression(f, quads[i].result);

        print_expression(f, quads[i].arg1);
        
        print_expression(f, quads[i].arg2);

        if(quads[i].label > 0 && quads[i].label != EMPTYLIST){
            fprintf(f, "%-10u ", quads[i].label+1);
        }else{
            if(quads[i].op == Q_JUMP && quads[i].label != EMPTYLIST){
                fprintf(f, "%-10u ", quads[i].label+1);
            }else{
                fprintf(f, "%-10s ", " ");
            } 
        }
        fprintf(f,"\n");
    }

    fprintf(f,"\n-------------------------------------------------------------------------------\n");
}