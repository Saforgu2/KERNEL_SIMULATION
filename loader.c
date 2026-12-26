#include <stdlib.h>
#include <inttypes.h>
#include "loader.h"
#include "kernel.h"
#include "mmu.h"

PCB* load_program (uint32_t prog_num)
{
    char name[16];
    uint32_t text, data;

    snprintf(name, sizeof(name), "prog%03" PRIu32 ".elf", prog_num);
    FILE *f = fopen(name, "r");
    if (f == NULL)
        return NULL;

    


    return NULL;
}