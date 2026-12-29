#include <stdlib.h>
#include <inttypes.h>
#include "loader.h"
#include "kernel.h"
#include "mmu.h"

PCB* load_program (uint32_t prog_num)
{
    char name[256];
    uint32_t text, data, pgb, vaddr, hexa, vpn, pfn;

    snprintf(name, sizeof(name), "prometheus/prog%03" PRIu32 ".elf", prog_num);
    FILE *f = fopen(name, "r");
    if (f == NULL) {
        return NULL;
    }

    if (fscanf(f, " .text %" SCNx32, &text) != 1 || fscanf(f, " .data %" SCNx32, &data) != 1 ||
        pt_alloc(&pgb) != 0) {
        fclose(f);
        return NULL;
    }

    for (vaddr = text; fscanf(f, "%" SCNx32, &hexa) == 1; vaddr += 4)
    {
        vpn = vaddr >> PAGE_SHIFT;
        if (pt_map(pgb, vpn) != 0) {
            process_mem_free(pgb);
            fclose(f);
            return NULL;
        }
        pfn = mem_read(pgb + vpn) & PTE_PFN;
        mem_write((pfn * PAGE_WORDS) + (vaddr & OFFSET_MASK) / 4, hexa);
    }
    fclose(f);

    PCB *pcb = calloc(1, sizeof(PCB));
    if (pcb == NULL) {
        process_mem_free(pgb);
        return NULL;
    }

    pcb->id         = global_id++;
    pcb->nice       = rand() % 256;
    pcb->life_time  = (rand() % cfg.duration + 100) / 2;  /* Probak egiteko */
    pcb->mm.code    = text;
    pcb->mm.data    = data;
    pcb->mm.pgb     = pgb;
    pcb->pc         = text;
    pcb->data_words = (vaddr - data) / 4;

    printf("Kargatuta %s: pgb=0x%06" PRIX32 ", data words=%" PRIu32 "\n",
           name, pgb, pcb->data_words);

    dump_data(pcb, "before");

    return pcb;
}

void dump_data (const PCB *pcb, const char *when)
{
    printf("P%u .data %s\n", pcb->id, when);
    for (uint32_t i = 0; i < pcb->data_words; i++) {
        uint32_t va  = pcb->mm.data + i * 4;
        uint32_t pfn = mem_read(pcb->mm.pgb + (va >> PAGE_SHIFT)) & PTE_PFN;
        uint32_t v   = mem_read(pfn * PAGE_WORDS + (va & OFFSET_MASK) / 4);
        printf("  0x%06X: %d\n", va, (int32_t) v);
    }
}