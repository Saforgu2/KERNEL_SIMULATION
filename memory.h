#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>

#define MEM_SIZE    0x1000000   /* 2^24 posiciones (palabras de 4 bytes) */
#define KERNEL_SIZE 0x400000    /* zona kernel: 0x000000 - 0x3FFFFF */
#define USER_START  KERNEL_SIZE /* zona usuario: 0x400000 - 0xFFFFFF */

#define PAGE_WORDS  1024                        /* 4 KiB orri bakoitza edo 1024 hitz orri bakotzeko*/
#define PT_ENTRIES  4096                        /* 2^24 / 4 KiB, Orri taula baten egon daitezken orri kopurua, lehenengo 12 bitak orria identifikatzeko eta besteak (12), orri barruko offset-a */
#define PT_SLOTS    (KERNEL_SIZE / PT_ENTRIES)  /* Kerneleko ingurunean egon daitezkeen orri-taula kopurua */
#define USER_FRAMES ((MEM_SIZE - USER_START) / PAGE_WORDS)

#define PTE_VALID   0x80000000  /* 1000 0000 0000 0000 0000 0000 0000 0000 */
#define PTE_PFN     0x00FFFFFF  /* 0000 0000 1111 1111 1111 1111 1111 1111 --> 24 bit*/

extern uint32_t *phys_mem;

void mem_init (void);
void mem_free (void);
uint32_t mem_read (uint32_t addr);
void mem_write (uint32_t addr, uint32_t value);
int pt_alloc (uint32_t *pgb);
int frame_alloc (uint32_t *pfn);
void process_mem_free (uint32_t pgb);
int pt_map (uint32_t pgb, uint32_t vpnum);

#endif