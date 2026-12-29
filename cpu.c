#include <stdio.h>
#include "cpu.h"
#include "mmu.h"
#include "memory.h"

StepResult cpu_step (HWThread *hwt)
{
    uint32_t pa;

    if (mmu_access(hwt, hwt->pc, &pa) != 0) {
        printf("\n");
        return STEP_FAULT;
    }
    printf("\n");
    hwt->ir = mem_read(pa);

    uint32_t op, r, rf1, rf2, addr;         // r: Helburu erregistroa. Beharrezkoa da erregistro bat beti

    op  = hwt->ir >> 28;
    r   = (hwt->ir >> 24) & 0xF;

    switch (op) {
        case 0x0: /* ld */
            addr = hwt->ir & 0x00FFFFFF;
            if (mmu_access(hwt, addr, &pa) != 0) {
                printf("\n");
                return STEP_FAULT;
            }
            printf("\n");
            hwt->regs[r] = mem_read(pa);
            break;
        case 0x1: /* str */
            addr = hwt->ir & 0x00FFFFFF;
            if (mmu_access(hwt, addr, &pa) != 0) {
                printf("\n");
                return STEP_FAULT;
            }
            printf("\n");
            mem_write(pa, hwt->regs[r]);
            break;
        case 0x2: /* add */
            rf1 = (hwt->ir >> 20) & 0xF;
            rf2 = (hwt->ir >> 16) & 0xF;
            hwt->regs[r] = hwt->regs[rf1] + hwt->regs[rf2];
            break;
        case 0xF: /* exit */
            return STEP_EXIT;
        default:
            return STEP_FAULT;
    }

    hwt->pc += 4;
    return STEP_OK;
}