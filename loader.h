#ifndef LOADER_H
#define LOADER_H

#include "kernel.h"

PCB* load_program (uint32_t prog_num);
void dump_data (const PCB *pcb, const char *when);

#endif