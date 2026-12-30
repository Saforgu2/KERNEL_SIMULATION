#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include "kernel.h"
#include "memory.h"
#include "mmu.h"

HWC cfg;
ProcessQueue pq;
// ProcessQueueSpecial pqs;
FinishedQueue fq;
HWThread hwt;


int main(int argc, char *argv[])
{
    pthread_t clock, timer, process_generator, sched_disp;

    HWC_init();
    PQ_init();
    global_init();
    mem_init();
    
    /*
    
    uint32_t pgb, paddr;
    HWThread hwt;
    uint32_t pgb;

    pt_alloc(&pgb);
    pt_map(pgb, 0);
    pt_map(pgb, 1);
    printf("pgb=%u s0=%08X s1=%08X\n", pgb, phys_mem[pgb], phys_mem[pgb + 1]);
    process_mem_free(pgb);
    printf("tras liberar: s0=%08X\n", phys_mem[pgb]);

    mem_write(USER_START, 1234);           //(probatzeko)
    printf("%u\n", mem_read(USER_START));
    
    Kendu dauteke 

    uint32_t pgb, paddr;
    
    pt_alloc(&pgb);
    pt_map(pgb, 0);
    pt_map(pgb, 1);
    
    if (mmu_translate(pgb, 0x000000, &paddr) == 0) printf("0x000000 -> %06X\n", paddr);
    if (mmu_translate(pgb, 0x000004, &paddr) == 0) printf("0x000004 -> %06X\n", paddr);
    if (mmu_translate(pgb, 0x001000, &paddr) == 0) printf("0x001000 -> %06X\n", paddr);
    if (mmu_translate(pgb, 0x001008, &paddr) == 0) printf("0x001008 -> %06X\n", paddr);
    if (mmu_translate(pgb, 0x002000, &paddr) != 0) printf("0x002000 -> ez mapeatua\n");
    
    

    pt_alloc(&pgb);
    pt_map(pgb, 0);
    pt_map(pgb, 1);

    hwt.ptbr = pgb;
    tlb_flush(&hwt);

    if (mmu_access(&hwt, 0x000000, &paddr) == 0) printf("-> %06X\n", paddr);
    if (mmu_access(&hwt, 0x000000, &paddr) == 0) printf("-> %06X\n", paddr);
    if (mmu_access(&hwt, 0x000004, &paddr) == 0) printf("-> %06X\n", paddr);
    if (mmu_access(&hwt, 0x001000, &paddr) == 0) printf("-> %06X\n", paddr);
    tlb_flush(&hwt);
    if (mmu_access(&hwt, 0x000000, &paddr) == 0) printf("-> %06X\n", paddr);

    */

    pthread_create(&clock, NULL, clock_run, NULL);
    pthread_create(&timer, NULL, timer_run, NULL);
    pthread_create(&process_generator, NULL, generate_process, NULL);
    pthread_create(&sched_disp, NULL, scheduler_run, NULL);

    pthread_join(clock, NULL);
    pthread_join(timer, NULL);
    pthread_join(process_generator, NULL);
    pthread_join(sched_disp, NULL);

    global_destroy();
    mem_free();
    return 0;
}
