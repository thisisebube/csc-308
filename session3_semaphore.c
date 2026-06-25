/*
 * CSC 308 - Operating Systems | Week 8
 * Practical Session 3: Semaphore Implementation in C
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#define NUM_THREADS      8
#define INCREMENT_COUNT  200000
#define MAX_CONCURRENT   3 

/* ── Shared resources ── */
long counter_mutex     = 0;
long counter_semaphore = 0;

pthread_mutex_t mtx;
sem_t           binary_sem;  
sem_t           counting_sem; 

int concurrent_count = 0;     
int max_observed     = 0;                    */
pthread_mutex_t stats_lock;

/* ── Helpers: nanosecond timer ── */
static struct timespec ts_start, ts_end;
static void timer_start(void) { clock_gettime(CLOCK_MONOTONIC, &ts_start); }
static double timer_stop(void) {
    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    return (ts_end.tv_sec  - ts_start.tv_sec) * 1e3
         + (ts_end.tv_nsec - ts_start.tv_nsec) / 1e6;
}

/* ── Thread: protect counter with pthread_mutex ── */
void *thread_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mtx);
        counter_mutex++;
        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

/* ── Thread: protect counter with binary semaphore ── */
void *thread_binary_sem(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        sem_wait(&binary_sem);
        counter_semaphore++;
        sem_post(&binary_sem);
    }
    return NULL;
}

/* ── Thread: counting semaphore — allows MAX_CONCURRENT simultaneous ── */
void *thread_counting_sem(void *arg) {
    int id = *(int *)arg;

    sem_wait(&counting_sem);   /* acquire one of MAX_CONCURRENT slots */

    pthread_mutex_lock(&stats_lock);
    concurrent_count++;
    if (concurrent_count > max_observed) max_observed = concurrent_count;
    printf("  Thread %d ENTERED critical section  (concurrent=%d)\n",
           id, concurrent_count);
    pthread_mutex_unlock(&stats_lock);

    /* Simulate work */
    volatile long dummy = 0;
    for (long i = 0; i < 5000000L; i++) dummy++;

    pthread_mutex_lock(&stats_lock);
    concurrent_count--;
    printf("  Thread %d EXITING  critical section  (concurrent=%d)\n",
           id, concurrent_count);
    pthread_mutex_unlock(&stats_lock);

    sem_post(&counting_sem);   /* release slot */
    return NULL;
}

/* ── Run a benchmark: create threads, join, report ── */
static double run_benchmark(void *(*fn)(void *), const char *label) {
    pthread_t threads[NUM_THREADS];
    timer_start();
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, fn, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    return timer_stop();
}

int main(void) {
    long expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("=== Practical Session 3: Semaphore Implementation in C ===\n");
    printf("Threads: %d  |  Increments/thread: %d  |  Expected: %ld\n\n",
           NUM_THREADS, INCREMENT_COUNT, expected);

    /* ── Part A: Mutex vs Binary Semaphore performance comparison ── */
    printf("--- Part A: Mutex vs Binary Semaphore ---\n");

    pthread_mutex_init(&mtx, NULL);
    double t_mutex = run_benchmark(thread_mutex, "Mutex");
    pthread_mutex_destroy(&mtx);
    printf("pthread_mutex : counter = %ld  (%s) | time = %.2f ms\n",
           counter_mutex,
           counter_mutex == expected ? "CORRECT" : "WRONG",
           t_mutex);

    sem_init(&binary_sem, 0, 1);
    double t_sem = run_benchmark(thread_binary_sem, "Binary Semaphore");
    sem_destroy(&binary_sem);
    printf("binary sem    : counter = %ld  (%s) | time = %.2f ms\n",
           counter_semaphore,
           counter_semaphore == expected ? "CORRECT" : "WRONG",
           t_sem);

    printf("\nObservation: Mutex is typically faster for simple binary exclusion.\n");
    printf("             Semaphore overhead comes from its generality.\n");

    /* ── Part B: Counting semaphore — resource pool experiment ── */
    printf("\n--- Part B: Counting Semaphore (max %d concurrent threads) ---\n",
           MAX_CONCURRENT);
    printf("Creating %d threads; only %d may be in the critical section at once.\n\n",
           NUM_THREADS, MAX_CONCURRENT);

    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    sem_init(&counting_sem, 0, MAX_CONCURRENT);
    pthread_mutex_init(&stats_lock, NULL);
    concurrent_count = 0;
    max_observed     = 0;

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL, thread_counting_sem, &ids[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    sem_destroy(&counting_sem);
    pthread_mutex_destroy(&stats_lock);

    printf("\nMax observed concurrency: %d (limit was %d)\n",
           max_observed, MAX_CONCURRENT);

    printf("\n--- Key Takeaways ---\n");
    printf("  * Mutex (binary):    best for simple mutual exclusion.\n");
    printf("  * Counting semaphore: ideal for resource pools — allows up\n");
    printf("    to N concurrent accesses (e.g. DB connections, printers).\n");
    printf("  * Use a counting semaphore over a mutex when you want to\n");
    printf("    permit controlled concurrent access, not strict exclusivity.\n");

    return 0;
}
