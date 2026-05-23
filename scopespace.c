#include "scopespace.h"
#include <stdlib.h>
#include <assert.h>

unsigned programVarOffset = 0;
unsigned functionLocalOffset = 0;
unsigned formalArgOffset = 0;
unsigned scopeSpaceCounter = 1;
stack_node * scopeoffsetstack = NULL;

scopespace_t currscopespace(void) {
    if (scopeSpaceCounter == 1) {
        return programvar;
    } else {
        if (scopeSpaceCounter % 2 == 0) {
            return formalarg;
        } else {
            return functionlocal;
        }
    }
}

unsigned currscopeoffset(void) {
    switch (currscopespace()) {
        case programvar: return programVarOffset;
        case functionlocal: return functionLocalOffset;
        case formalarg: return formalArgOffset;
        default: assert(0);
    }
}

void inccurrscopeoffset(void) {
    switch (currscopespace()) {
        case programvar: ++programVarOffset; break;
        case functionlocal: ++functionLocalOffset; break;
        case formalarg: ++formalArgOffset; break;
        default: assert(0);
    }
}

void enterscopespace(void) {
    ++scopeSpaceCounter;
}

void exitscopespace(void) {
    assert(scopeSpaceCounter > 1);
    --scopeSpaceCounter;
}

void resetformalargsoffset(void) {
    formalArgOffset = 0;
}

void resetfunctionlocalsoffset(void) {
    functionLocalOffset = 0;
}

void restorecurrscopeoffset(unsigned n) {
    switch (currscopespace()) {
        case programvar: programVarOffset = n; break;
        case functionlocal: functionLocalOffset = n; break;
        case formalarg: formalArgOffset = n; break;
        default: assert(0);
    }
}

void push_stack(unsigned offset){
    stack_node * new_node = (stack_node *)malloc(sizeof(stack_node));
    if(!new_node) exit(1);
    new_node->offset = offset;
    new_node->next = scopeoffsetstack;
    scopeoffsetstack = new_node; 
}

unsigned pop_stack(){
    stack_node* pop_node = scopeoffsetstack;
    if(!pop_node) exit(1);
    unsigned offset = pop_node->offset;
    scopeoffsetstack = scopeoffsetstack->next;
    free(pop_node);
    return offset;
}