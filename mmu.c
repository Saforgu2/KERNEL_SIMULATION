#include "memory.h"
#include "mmu.h"

int mmu_translate (uint32_t ptbr, uint32_t vaddr, uint32_t *paddr)
{
    uint32_t vpn, offset, pte;

    if (vaddr >= VADDR_LIMIT)
        return -1;

    vpn    = vaddr >> PAGE_SHIFT;
    offset = vaddr & OFFSET_MASK;

    pte = mem_read(ptbr + vpn);
    if (!(pte & PTE_VALID))
        return -1;

    *paddr = (pte & PTE_PFN) * PAGE_WORDS + offset / 4;
    return 0;
}