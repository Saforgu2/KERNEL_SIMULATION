#include "memory.h"
#include "mmu.h"
#include <stdio.h>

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
/* Vacia la TLB (en cada cambio de contexto, como pide el PDF) */
void tlb_flush (HWThread *hwt)
{
    uint32_t i;

    for (i = 0; i < TLB_SIZE; i++)
        hwt->tlb.entries[i].valid = 0;
    hwt->tlb.next = 0;
}

/* Lehelengo itzulpena egiteko TLB erabili; arazoren bat ematen badu orri taula erabili */
int mmu_access (HWThread *hwt, uint32_t vaddr, uint32_t *paddr)
{
    uint32_t i, vpn, offset, pte, pfn;

    if (vaddr >= VADDR_LIMIT)
        return -1;
    vpn    = vaddr >> PAGE_SHIFT;
    offset = vaddr & OFFSET_MASK;

    for (i = 0; i < TLB_SIZE; i++) {            
        if (hwt->tlb.entries[i].valid && hwt->tlb.entries[i].vpn == vpn) {
            printf("TLB hit  ");                   
            *paddr = hwt->tlb.entries[i].pfn * PAGE_WORDS + offset / 4;
            return 0;
        }
    }


    printf("TLB miss ");
    // TODO Aqui no es mmu_translate?
    pte = mem_read(hwt->ptbr + vpn);               
    if (!(pte & PTE_VALID))
        return -1;
    pfn = pte & PTE_PFN;

    i = hwt->tlb.next;                            
    hwt->tlb.entries[i].valid = 1;
    hwt->tlb.entries[i].vpn   = vpn;
    hwt->tlb.entries[i].pfn   = pfn;
    hwt->tlb.next = (i + 1) % TLB_SIZE;           

    *paddr = pfn * PAGE_WORDS + offset / 4;
    return 0;
}