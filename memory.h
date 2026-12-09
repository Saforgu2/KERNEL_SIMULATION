#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>

#define MEM_SIZE    0x1000000   /* 2^24 posiciones (palabras de 4 bytes) */
#define KERNEL_SIZE 0x400000    /* zona kernel: 0x000000 - 0x3FFFFF */
#define USER_START  KERNEL_SIZE /* zona usuario: 0x400000 - 0xFFFFFF */

extern uint32_t *phys_mem;

void mem_init (void);
void mem_free (void);
uint32_t mem_read (uint32_t addr);
void mem_write (uint32_t addr, uint32_t value);

#endif