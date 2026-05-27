#ifndef VM_H
#define VM_H

#include <stdio.h>
#include <stdlib.h>
#include "vac_files/t_code.h"

void read_binary_file(char *exeName);
const char* vmopcode_to_string(vmopcode op);
void print_arg(FILE* f, vmarg* arg);
void print_constants(FILE* f);
#endif
