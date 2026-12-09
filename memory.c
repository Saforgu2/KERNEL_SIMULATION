#include <stdio.h>
#include <stdlib.h>
#include "memory.h"

uint32_t *phys_mem;

void mem_init (void)
{
    phys_mem = calloc(MEM_SIZE, sizeof(uint32_t));
    if (phys_mem == NULL) {
        fprintf(stderr, "Ezin da memoria fisikoa erreserbatu\n");
        exit(1);
    }
}

void mem_free (void)
{
    free(phys_mem);
    phys_mem = NULL;
}

uint32_t mem_read (uint32_t addr)
{
    return phys_mem[addr];
}

void mem_write (uint32_t addr, uint32_t value)
{
    phys_mem[addr] = value;
}