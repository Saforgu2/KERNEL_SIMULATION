#include <stdio.h>
#include <stdlib.h>
#include "memory.h"
#include <string.h>

uint32_t *phys_mem;

uint8_t pt_used[PT_SLOTS];
uint8_t frame_used[USER_FRAMES];

void mem_init (void)
{
    phys_mem = calloc(MEM_SIZE, sizeof(uint32_t));
    if (phys_mem == NULL) {
        fprintf(stderr, "Ezin da memoria fisikoa erreserbatu\n");
        exit(1);
    }
    memset(pt_used, 0, sizeof(pt_used));
    memset(frame_used, 0, sizeof(frame_used));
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

int pt_alloc (uint32_t *pgb)
{
    int i, found = -1;
    for (i = 0; i < PT_SLOTS; i++)
    {
        if (!pt_used[i]) {
            found = 0;
            pt_used[i] = 1;
            *pgb = i * PT_ENTRIES;
            memset(&phys_mem[*pgb], 0, PT_ENTRIES * sizeof(uint32_t));
            break;
        }
    }
    return found;
}

int frame_alloc (uint32_t *pfn)
{
    uint32_t i;
    int found = -1;
    for (i = 0; i < USER_FRAMES; i++)
    {
        if (!frame_used[i]) {
            found = 0;
            frame_used[i] = 1;
            *pfn = USER_START / PAGE_WORDS + i;
            memset(&phys_mem[*pfn * PAGE_WORDS], 0, PAGE_WORDS * sizeof(uint32_t));
            break;
        }
    }
    return found;
}

void process_mem_free (uint32_t pgb)
{
    uint32_t vpn, pte;
    for (vpn = 0; vpn < PT_ENTRIES; vpn++)
    {
        pte = phys_mem[pgb + vpn];
        if (pte & PTE_VALID) {
            frame_used[(pte & PTE_PFN) - USER_START / PAGE_WORDS] = 0;
            phys_mem[pgb + vpn] = 0;
        }
    }
    pt_used[pgb / PT_ENTRIES] = 0;
}

int pt_map (uint32_t pgb, uint32_t vpnum)
{
    uint32_t pfn;

    if (vpnum >= PT_ENTRIES)
        return -1;
    if (phys_mem[pgb + vpnum] & PTE_VALID)
        return 0;
    if (frame_alloc(&pfn) < 0)
        return -1;
    phys_mem[pgb + vpnum] = PTE_VALID | pfn;
    return 0;
}