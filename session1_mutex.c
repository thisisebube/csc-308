/*
 * CSC 308 - Operating Systems | Week 8
 * Practical Session 1: Mutex Lock Demonstration
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 10
#define INCREMENT_COUNT 100000

/* Shared counter - accessed by all threads */
long shared_counter_with_mutex = 0;
long shared_counter_without_mutex = 0;

pthread_mutex_t mutex;

/* Thread function: increments counter WITH mutex protection */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        pthread_mutex_lock(&mutex);
        shared_counter_with_mutex++;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

/* Thread function: increments counter WITHOUT mutex protection (race condition) */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENT_COUNT; i++) {
        shared_counter_without_mutex++;  /* Unsafe - data race! */
    }
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    long expected = (long)NUM_THREADS * INCREMENT_COUNT;

    printf("=== Practical Session 1: Mutex Lock Demonstration ===\n");
    printf("Threads: %d | Increments per thread: %d\n", NUM_THREADS, INCREMENT_COUNT);
    printf("Expected final counter value: %ld\n\n", expected);

    /* --- Test 1: WITHOUT mutex --- */
    printf("--- Running WITHOUT mutex (non-deterministic / race condition) ---\n");
    shared_counter_without_mutex = 0;
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, increment_without_mutex, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    printf("Counter WITHOUT mutex : %ld  (expected %ld)\n", shared_counter_without_mutex, expected);
    if (shared_counter_without_mutex != expected) {
        printf("  *** Data race detected! Counter is INCORRECT. ***\n\n");
    } else {
        printf("  (Got lucky this run — try again, result may differ)\n\n");
    }

    /* --- Test 2: WITH mutex --- */
    printf("--- Running WITH mutex (safe, deterministic) ---\n");
    shared_counter_with_mutex = 0;
    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, increment_with_mutex, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    pthread_mutex_destroy(&mutex);

    printf("Counter WITH mutex    : %ld  (expected %ld)\n", shared_counter_with_mutex, expected);
    if (shared_counter_with_mutex == expected) {
        printf("  *** Counter is CORRECT. Mutex protection works! ***\n");
    } else {
        printf("  *** Unexpected error — counter mismatch. ***\n");
    }

    printf("\nNote: Run the program multiple times without mutex to observe\n");
    printf("      non-deterministic, differing results each run.\n");
    return 0;
}
