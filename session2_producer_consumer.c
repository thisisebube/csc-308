/*
 * CSC 308 - Operating Systems | Week 8
 * Practical Session 2: Producer-Consumer Simulation
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE   5
#define NUM_ITEMS     12  
#define PRODUCER_SLEEP_US  200000
#define CONSUMER_SLEEP_US  350000 

/* ── Circular buffer ── */
int buffer[BUFFER_SIZE];
int in  = 0;
int out = 0;

/* ── Semaphores ── */
sem_t sem_mutex;
sem_t sem_empty;
sem_t sem_full;

/* ── Utility: print buffer state ── */
void print_buffer_status(const char *actor, int item, int count) {
    int val_full;
    sem_getvalue(&sem_full, &val_full);
    printf("[%s] item=%-3d  buffer_used=%d/%d\n",
           actor, item, val_full, BUFFER_SIZE);
}

/* ── Producer thread ── */
void *producer(void *arg) {
    int id = *(int *)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        int item = id * 100 + i;

        usleep(PRODUCER_SLEEP_US);

        sem_wait(&sem_empty);
        sem_wait(&sem_mutex);

        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        print_buffer_status("PRODUCER", item, i);

        sem_post(&sem_mutex);
        sem_post(&sem_full);
    }
    printf("[PRODUCER %d] done.\n", id);
    return NULL;
}

/* ── Consumer thread ── */
void *consumer(void *arg) {
    int id = *(int *)arg;
    for (int i = 1; i <= NUM_ITEMS; i++) {
        usleep(CONSUMER_SLEEP_US);

        sem_wait(&sem_full);
        sem_wait(&sem_mutex);

        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        print_buffer_status("CONSUMER", item, i);

        sem_post(&sem_mutex);
        sem_post(&sem_empty);
    }
    printf("[CONSUMER %d] done.\n", id);
    return NULL;
}

int main(void) {
    printf("=== Practical Session 2: Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d  |  Items per thread: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    /* Initialise semaphores */
    sem_init(&sem_mutex, 0, 1);
    sem_init(&sem_empty, 0, BUFFER_SIZE);
    sem_init(&sem_full,  0, 0);

    pthread_t prod_thread, cons_thread;
    int prod_id = 1, cons_id = 1;

    pthread_create(&prod_thread, NULL, producer, &prod_id);
    pthread_create(&cons_thread, NULL, consumer, &cons_id);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    /* Cleanup */
    sem_destroy(&sem_mutex);
    sem_destroy(&sem_empty);
    sem_destroy(&sem_full);

    printf("\nSimulation complete. No deadlocks or buffer overflows occurred.\n");
    printf("Tip: Try changing PRODUCER_SLEEP_US / CONSUMER_SLEEP_US to observe\n");
    printf("     buffer filling/emptying at different speeds.\n");
    return 0;
}
