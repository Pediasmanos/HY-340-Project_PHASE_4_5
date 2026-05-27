#ifndef SCOPESPACE_H
#define SCOPESPACE_H

enum scopespace_t {
    programvar,
    functionlocal,
    formalarg
};
typedef enum scopespace_t scopespace_t;

struct stack_node {
    unsigned offset;
    struct stack_node* next;
};
typedef struct stack_node stack_node;


scopespace_t currscopespace(void);
unsigned currscopeoffset(void);
void inccurrscopeoffset(void);
void enterscopespace(void);
void exitscopespace(void);
void resetformalargsoffset(void);
void resetfunctionlocalsoffset(void);
void restorecurrscopeoffset(unsigned n);
void push_stack(unsigned offset);
unsigned pop_stack();

#endif