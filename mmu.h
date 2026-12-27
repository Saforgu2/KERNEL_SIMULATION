#ifndef MMU_H
#define MMU_H

#include <stdint.h>
#include "machine.h"

#define PAGE_SHIFT   12          /* 2^12 = 4096 byte orri bakoitzeko */
#define OFFSET_MASK  0xFFF
#define VADDR_LIMIT  0x1000000   /* 2^24: hilbide birtual  */

/* 0 ondo itzultzen badu, -1 helbidea ez bada baliozkoa */
int mmu_translate (uint32_t ptbr, uint32_t vaddr, uint32_t *paddr);

void tlb_flush (HWThread *hwt);
int mmu_access (HWThread *hwt, uint32_t vaddr, uint32_t *paddr);

#endif