#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "mmu.h"
#include "kernel.h"
#include "loader.h"
#include "machine.h"

uint32_t global_id;
uint32_t global_time;
uint32_t global_tick;
uint32_t ct_end;
uint32_t ct_done;
uint32_t tg_done;
uint32_t tsd_done;
uint32_t tick_gen;
uint32_t remaining_threads;  // Zenbat thread-ek bukatu duten

pthread_mutex_t ct_mutex;
pthread_mutex_t tg_mutex;
pthread_mutex_t tsd_mutex;
pthread_mutex_t threads_run_mutex;
pthread_mutex_t thread_remaining_mutex;
pthread_mutex_t thread_in_use_mutex;

pthread_cond_t  ct_cond;
pthread_cond_t  ct_cond2;
pthread_cond_t  tg_cond;
pthread_cond_t  tg_cond2;
pthread_cond_t  tsd_cond;
pthread_cond_t  tsd_cond2;
pthread_cond_t  thread_run_cond;
pthread_cond_t  thread_run_cond2;

void PQ_init ()
{
    pq.first = NULL;
    pq.last  = NULL;
    pq.size  = 0;

    // pqs.first = NULL;
    // pqs.last  = NULL;
    // pqs.size  = 0;

    fq.first = NULL;
    fq.last  = NULL;
    fq.size  = 0;

    pthread_mutex_init(&pq.mutex, NULL);
    // pthread_mutex_init(&pqs.mutex, NULL);
}

void global_init ()
{

    global_id = 0;
    global_time = 0;
    global_tick = 0;
    
    tick_gen = 0;

    ct_end = 0;
    ct_done = 0;
    tg_done = 0;
    tsd_done = 0;
    remaining_threads = 0;

    pthread_mutex_init (&ct_mutex, NULL);
    pthread_mutex_init (&tg_mutex, NULL);
    pthread_mutex_init (&tsd_mutex, NULL);
    pthread_mutex_init (&threads_run_mutex, NULL);
    pthread_mutex_init (&thread_in_use_mutex, NULL);
    pthread_mutex_init (&thread_remaining_mutex, NULL);
    
    pthread_cond_init  (&ct_cond, NULL);
    pthread_cond_init  (&ct_cond2, NULL);
    pthread_cond_init  (&tg_cond, NULL);
    pthread_cond_init  (&tg_cond2, NULL);
    pthread_cond_init  (&tsd_cond, NULL);
    pthread_cond_init  (&tsd_cond2, NULL);
    pthread_cond_init  (&thread_run_cond, NULL);
    pthread_cond_init  (&thread_run_cond2, NULL);

    srand(time(NULL));
}

void HWC_init ()
{
    uint32_t n;

    printf("Sartu cpus balioa: ");
    scanf("%u", &n);
    cfg.n_cpus= n;
    
    printf("Sartu cores balioa: ");
    scanf("%u", &n);
    cfg.cores = n;

    printf("Sartu hwthreads balioa: ");
    scanf("%u", &n);
    cfg.hwthreads = n;

    printf("Sartu clock-freq balioa: ");
    scanf("%u", &n);
    cfg.clock_freq = n;

    printf("Sartu timer-freq balioa: ");
    scanf("%u", &n);
    cfg.timer_freq = n;

    printf("Sartu duration balioa: ");
    scanf("%u", &n);
    cfg.duration = n;

    printf("Sartu prozesuak sortzeko frekuentzia balioa: ");
    scanf("%u", &n);
    cfg.process_freq = n;

    cfg.threads_in_use = 0;

    cpus_alloc();

    printf("egitura hasieratuta\n");
}

void global_destroy(void)
{
    pthread_mutex_destroy(&ct_mutex);
    pthread_mutex_destroy(&tg_mutex);
    pthread_mutex_destroy(&tsd_mutex);
    pthread_mutex_destroy(&threads_run_mutex);
    pthread_mutex_destroy(&thread_in_use_mutex);
    pthread_mutex_destroy(&thread_remaining_mutex);

    pthread_cond_destroy(&ct_cond);
    pthread_cond_destroy(&ct_cond2);
    pthread_cond_destroy(&tg_cond);
    pthread_cond_destroy(&tg_cond2);
    pthread_cond_destroy(&tsd_cond);
    pthread_cond_destroy(&tsd_cond2);
    pthread_cond_destroy(&thread_run_cond);
    pthread_cond_destroy(&thread_run_cond2);

    print_cpus();

    free_pq();
    free_fq();
    // free_pqs();
    free_cpus();
}

void *clock_run (void *arg)
{
    pthread_mutex_lock(&ct_mutex);
    while (!ct_end)
    {
        while(ct_done < cfg.clock_freq) pthread_cond_wait(&ct_cond, &ct_mutex); // 1 = Hz
        //printf("Tick clock\n");
        ct_done = 0;
        global_time++;
        if (global_time >= cfg.duration) {
            ct_end = 1;
            //printf("clock\n");

            pthread_cond_signal(&tg_cond);
            pthread_cond_signal(&tsd_cond);  
            pthread_cond_broadcast(&thread_run_cond);
        }
        pthread_cond_broadcast(&ct_cond2);
    }
    pthread_mutex_unlock(&ct_mutex);

    print_pq();

    return NULL;
}

void *timer_run (void *arg) //numero de ciclos/ticks= timerfreq 5--> 1ciclo cada 4ticks
{
    uint32_t ct_cycles = 0;

    pthread_mutex_lock(&ct_mutex);
    while (!ct_end)
    {
        ct_done++;
        ct_cycles++;

        if (ct_cycles == cfg.timer_freq) {
            ct_cycles = 0;

            if (global_tick % cfg.process_freq == 0) {
                pthread_mutex_lock(&tg_mutex);
                tg_done = 1;
                pthread_cond_signal(&tg_cond);
                while (tg_done)
                    pthread_cond_wait(&tg_cond2, &tg_mutex);
                pthread_mutex_unlock(&tg_mutex);
            }

            pthread_mutex_lock(&tsd_mutex);
            tsd_done = 1;
            pthread_cond_signal(&tsd_cond);
            while (tsd_done)
                pthread_cond_wait(&tsd_cond2, &tsd_mutex);
            pthread_mutex_unlock(&tsd_mutex);

            global_tick++;
            //printf("Cycle\n");
        }

        if (cfg.threads_in_use > 0) {
            pthread_mutex_lock(&threads_run_mutex);
            remaining_threads = 0;
            tick_gen++;
            pthread_cond_broadcast(&thread_run_cond);
            while (remaining_threads < cfg.threads_in_use)
                pthread_cond_wait(&thread_run_cond2, &threads_run_mutex);
            pthread_cond_signal(&thread_run_cond);
            pthread_mutex_unlock(&threads_run_mutex);
        }

        if (ct_done >= cfg.clock_freq) {
            pthread_cond_signal(&ct_cond);
            while (ct_done >= cfg.clock_freq && !ct_end)
                pthread_cond_wait(&ct_cond2, &ct_mutex);
        }
    }
    pthread_mutex_unlock(&ct_mutex);

    return NULL;
}

void *generate_process (void *arg)
{
    pthread_mutex_lock(&tg_mutex);
    uint32_t next_prog = 0;
    while (!ct_end)
    {
        while (!tg_done && !ct_end)
            pthread_cond_wait(&tg_cond, &tg_mutex);

        if (!ct_end) {
            PCB *pcb = load_program(next_prog);
            if (pcb != NULL) {
                add_process_to_queue(pcb);
                next_prog++;
            }
            /*
            printf("------------------------------------\n");
            printf("PCB id: %u\n",       pcb->id);
            printf("PCB life_time: %u\n", pcb->life_time);
            printf("------------------------------------\n");
            */

            tg_done = 0;
            pthread_cond_signal(&tg_cond2);
        }
    }
    pthread_mutex_unlock(&tg_mutex);
    return NULL;
}

void *scheduler_run(void *arg)
{
    pthread_mutex_lock(&tsd_mutex);
    while (!ct_end)
    {
        while (!tsd_done && !ct_end)
            pthread_cond_wait(&tsd_cond, &tsd_mutex);
        
        if(!ct_end) {
            //printf("scheduler:  %u\n", global_tick);
            GT_size();
            tsd_done = 0;
            pthread_cond_signal(&tsd_cond2);
        }
    }
    pthread_mutex_unlock(&tsd_mutex);
    return NULL;
}

// KENDU DAITEKE
PCB *create_pcb ()
{
    PCB *pcb = calloc(1, sizeof(PCB));
    uint8_t nice = rand() % 256;
    uint32_t ran_dur = (rand() % cfg.duration + 100)  / 2;

    pcb->nice      = nice;
    pcb->id        = global_id;
    pcb->life_time = ran_dur;
    pcb->next      = NULL;
    pcb->behind    = NULL;

    global_id++;

    return pcb;
}

void add_process_to_queue (PCB *pcb)
{
    pcb->next   = NULL;
    pcb->behind = NULL;

    if ( pcb->nice < 200)
    {
        if (pq.first == NULL) {
        
            pq.first = pcb;
            pq.last  = pcb;
        }
        else {
            pcb->next         = pq.last;
            pcb->next->behind = pcb;
            pq.last           = pcb;
        }
        pq.size++;
    }else{
        if (pq.first == NULL) {
        
            pq.first = pcb;
            pq.last  = pcb;
        }
        else {
            pcb->next         = pq.last;
            pcb->next->behind = pcb;
            pq.last           = pcb;
        }
        pq.size++;
    }
    pcb->state = READY;
    
}

void add_finished_to_queue (PCB *pcb)
{
    pcb->next   = NULL;
    pcb->behind = NULL;
   
    if (fq.first == NULL) 
    {
        fq.first = pcb;
        fq.last  = pcb;
    }
    else {
        pcb->next       = fq.last;
        fq.last->behind = pcb;
        fq.last         = pcb;
    }
    fq.size++;
    
    pcb->state = FINISHED;
}

void cpus_alloc ()
{
    cfg.cpus = malloc(cfg.n_cpus * sizeof(CPU));
    uint8_t i, j;
    uint32_t kop = cfg.cores * cfg.hwthreads;
    for (i = 0; i < cfg.n_cpus; i++)
    {
        cfg.cpus[i].threads = calloc(kop, sizeof(TCB));
        cfg.threads_per_cpu = kop;
        cfg.cpus[i].id = i;
        for (j = 0; j < kop; j++)
        {
            cfg.cpus[i].threads[j].id            = j;
            cfg.cpus[i].threads[j].t_args        = malloc(sizeof(ThreadArgs));
            cfg.cpus[i].threads[j].t_args->pcb    = NULL;
        }
    }
}

void print_pq () 
{
    printf("Sartu da\n");
    PCB *current;
    if (pq.size >= 1)
    {
        current = pq.last;
        while (current)
        {
            printf("PROZESUAN:\n");
            printf("PCB id: %u\n",        current->id);
            printf("PCB life_time: %u\n", current->life_time);
            printf("------------------------------------\n");
            current = current->next;
        }
    }

    /*
    if (pqs.size >= 1)
    {
        current = pqs.last;
        while (current)
        {
            printf("ESPEZIALAK:\n");
            printf("PCB id: %u\n",        current->id);
            printf("PCB life_time: %u\n", current->life_time);
            printf("------------------------------------\n");
            current = current->next;
        }
    }
    */

    if (fq.size >= 1)
    {
        current = fq.last;
        while (current)
        {
            printf("BUKATUTA:\n");
            printf("PCB id: %u\n",        current->id);
            printf("PCB life_time: %u\n", current->life_time);
            printf("------------------------------------\n");
            current = current->next;
        }
    }

    printf("Irten da\n");
}

void free_pq ()
{
    if (pq.size > 0) {
        PCB *current = pq.last, *next;
        while (current)
        {
            next = current->next;
            free(current);

            current = next;
        }
        pq.last = pq.first = NULL;
        pq.size = 0;
    }
}

void free_fq ()
{
    if (fq.size > 0) {
        PCB *current = fq.last, *next;
        while (current)
        {
            next = current->next;
            free(current);

            current = next;
        }
        fq.last = fq.first = NULL;
        fq.size = 0;
    }
}
/*
void free_pqs ()
{
    if (pqs.size > 0) {
        PCB *current = pqs.last, *next;
        while (current)
        {
            next = current->next;
            free(current);

            current = next;
        }
        pqs.last = pqs.first = NULL;
        pqs.size = 0;
    }
}
*/

void print_cpus ()
{
    uint8_t i, j;
    for (i = 0; i < cfg.n_cpus; i++)
    {
        printf("Cpua: %u\n", i);
        for (j = 0; j < (cfg.cores * cfg.hwthreads); j++)
        {
            printf("Hariare id: %u\n", cfg.cpus[i].threads[j].id);
        }
    }
}

void free_cpus ()
{   
    uint8_t i;
    for(i=0; i< cfg.n_cpus; i++)
    {
        free(cfg.cpus[i].threads);
    }
    free(cfg.cpus);
}

void *process_run (void *args)
{
    ThreadArgs *thread = (ThreadArgs *) args;
    PCB *pcb = thread->pcb;
    uint32_t my_gen = thread->gen;
    uint32_t process_time = 0;
    //printf("Haria exekutatzen\n");
    pthread_mutex_lock(&threads_run_mutex);
    while (!ct_end)
    {
        //printf("Lehenengo whilea-era sartzen egin da\n");
        while (my_gen == tick_gen && !ct_end)
        {
            pthread_cond_wait(&thread_run_cond, &threads_run_mutex);
            //printf("Lehenengo while-aren barruan\n");
        }
        
        if (ct_end)
            break;
        
        pcb->life_time -= 1;
        my_gen = tick_gen;
        process_time++;

        pthread_mutex_lock(&thread_remaining_mutex);
        remaining_threads++;
        pthread_cond_signal(&thread_run_cond2);
        pthread_mutex_unlock(&thread_remaining_mutex);

        if (pcb->life_time == 0 || process_time >= QUANTUM)
            break;
    }
    pthread_mutex_lock(&thread_in_use_mutex);
    cfg.threads_in_use -= 1;
    if (pcb->life_time == 0)
        add_finished_to_queue(pcb);
    else
        add_process_to_queue(pcb);
    pthread_mutex_unlock(&thread_in_use_mutex);

    /*
    printf("BUKATUTA:\n");
    printf("PCB id: %u\n",        pcb->id);
    printf("PCB life_time: %u\n", pcb->life_time);
    printf("------------------------------------\n");

    Egoera aldatu (FINISHED) eta gehitu bukatuen listara
    */
    thread->pcb = NULL;

    pthread_mutex_unlock(&threads_run_mutex);

    return NULL;
}
/* 
PCB *queue_pop (ProcessQueue *q)
{
    PCB *pcb = q->first;
    
    q->first = pcb->behind;
    if (q->first == NULL)
    q->last = NULL;
    else
    q->first->next = NULL;
q->size--;
return pcb;
}
*/

void GT_size ()
{
    if (pq.size > 0) {
        uint32_t i = 0, j;
        uint8_t found = 0;
        while (!found && i < cfg.n_cpus)
        {
            for (j = 0; j < cfg.threads_per_cpu; j++)
            {
                if (cfg.cpus[i].threads[j].t_args->pcb == NULL) 
                {
                    found = 1;
                    break;
                }
            }
            if (!found)
                i++;
        }
        
        if (found)
        {
            TCB *tcb = &cfg.cpus[i].threads[j];
            PCB *pcb = pq.first;

            tcb->t_args->hwt.pc = pcb->pc;
            tcb->t_args->hwt.ptbr = pcb->mm.pgb;

            memcpy(tcb->t_args->hwt.regs, pcb->regs, sizeof(tcb->t_args->hwt.regs));
            tlb_flush(&tcb->t_args->hwt);

            printf("[Dispatcher] P%u -> CPU %u thread %u (ptbr=0x%06X pc=0x%06X)\n", pcb->id, i, j, tcb->t_args->hwt.ptbr, tcb->t_args->hwt.pc);

            cfg.cpus[i].threads[j].t_args->pcb = pq.first;
            pq.first->state = RUNNING;
            pq.first = pq.first->behind;

            if (pq.first == NULL) {
                pq.last  = NULL;
            }
            else {
                pq.first->next = NULL;
            }
            pq.size--;
            cfg.threads_in_use++;
            cfg.cpus[i].threads[j].t_args->gen = tick_gen;
            pthread_create(&cfg.cpus[i].threads[j].thread, NULL, process_run, cfg.cpus[i].threads[j].t_args);

            /*
            printf("PCB id: %u\n",       cfg.cpus[i].threads[j].t_args.pcb->id);
            printf("PCB life_time: %u\n", cfg.cpus[i].threads[j].t_args.pcb->life_time);
            printf("------------------------------------\n");

            free(cfg.cpus[i].threads[j].pcb);

            cfg.cpus[i].threads[j].pcb = NULL;
            */
        }
    }
}
