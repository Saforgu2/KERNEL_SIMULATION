#ifndef KERNEL_H
#define KERNEL_H

#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include "memory.h"
#include "machine.h"

#define READY    0
#define RUNNING  1
#define FINISHED 2

#define QUANTUM  20

/* Esleitutako azken ID-adierazten du */
extern uint32_t global_id; 
extern uint32_t global_time;
extern uint32_t global_tick;
extern uint32_t ct_end;
extern uint32_t ct_done;
extern uint32_t tg_done;
extern uint32_t tsd_done;
extern uint32_t tick_gen;
extern uint32_t remaining_threads;  // Zenbat thread-ek bukatu duten

extern pthread_mutex_t ct_mutex;
extern pthread_mutex_t tg_mutex;
extern pthread_mutex_t tsd_mutex;
extern pthread_mutex_t threads_run_mutex;
extern pthread_mutex_t thread_remaining_mutex;
extern pthread_mutex_t thread_in_use_mutex;

extern pthread_cond_t  ct_cond;
extern pthread_cond_t  ct_cond2;
extern pthread_cond_t  tg_cond;
extern pthread_cond_t  tg_cond2;
extern pthread_cond_t  tsd_cond;
extern pthread_cond_t  tsd_cond2;
extern pthread_cond_t  thread_run_cond;
extern pthread_cond_t  thread_run_cond2;

typedef struct MM
{
    uint32_t data;
    uint32_t code;
    uint32_t pgb;
} MM;

// PCB-aren egitura
typedef struct PCB
{
    uint8_t state;
    uint8_t nice;
    uint32_t id;
    uint32_t life_time;
    uint32_t pc;
    uint32_t data_words; //TODO esto pq? si y alo estamos haciendo en mm.data, en el pdf solo mm.data --> Para saber donde termina el segmento de .data
    uint32_t regs[REGS_NUM];
    struct PCB *next;
    struct PCB *behind;
    MM mm;
} PCB;

typedef struct ThreadArgs
{
    uint32_t gen;
    PCB *pcb;
} ThreadArgs;

typedef struct TCB
{
    uint32_t id;
    HWThread hwt;
    pthread_t thread;
    ThreadArgs *t_args;
} TCB;

typedef struct CPU
{
    uint32_t id;
    TCB *threads;
} CPU;

/*  HW-aren configutazioa*/
typedef struct HWC
{
    CPU *cpus;
    uint8_t  n_cpus;
    uint8_t  threads_per_cpu, threads_in_use;
    uint8_t  cores, hwthreads;
    uint32_t clock_freq;     /*Hz-etan*/
    uint32_t timer_freq;    /*  Tick arteko erloju-zikloak*/
    uint32_t duration;      /*  Simulazioaren iraupena*/
    uint32_t process_freq;
} HWC;

extern HWC cfg;

/*ProcessQueue-ren egitura*/
typedef struct ProcessQueue
{
    PCB *first, *last;
    uint32_t size;
    pthread_mutex_t mutex;
} ProcessQueue;

extern ProcessQueue pq;

/*
typedef struct ProcessQueueSpecial
{
    PCB *first, *last;
    uint32_t size;
    pthread_mutex_t mutex;
} ProcessQueueSpecial;

extern ProcessQueueSpecial pqs;
*/

typedef struct FinishedQueue
{
    PCB *first, *last;
    uint32_t size;
} FinishedQueue;

extern FinishedQueue fq;

void PQ_init ();
void HWC_init ();
void global_init ();
void ProcessGenerator ();
void global_destroy ();
void *clock_run (void *arg);
void *timer_run (void *arg);
void *generate_process (void *arg);
void *scheduler_run (void *arg);
void add_process_to_queue (PCB *pcb);
void add_finished_to_queue (PCB *pcb);
void print_pq ();
void free_pq ();
void free_pqs ();
void free_fq ();
void free_cpus ();
void cpus_alloc ();
void print_cpus ();
void *process_run (void *args);
void GT_size ();
//PCB *queue_pop (ProcessQueue *q);


PCB *create_pcb ();

#endif