#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

#define REGS_NUM    16
#define TLB_SIZE    8

typedef struct TLB_Entry
{
    uint8_t valid;
    uint32_t vpn, pfn;
} TLB_Entry;

typedef struct TLB
{
    TLB_Entry entries[TLB_SIZE];
    uint32_t next;
} TLB;

typedef struct HWThread
{
    uint32_t pc;
    uint32_t ir;
    uint32_t ptbr;
    uint32_t regs[REGS_NUM];
    TLB tlb;
} HWThread;

#endif