# CSC 308 - Operating Systems | Week 8
# Makefile for all four Practical Sessions

CC      = gcc
CFLAGS  = -Wall -Wextra -O2
LDFLAGS = -lpthread

# Session 4 needs no extra flags (System V IPC is in libc)
TARGETS = session1_mutex session2_producer_consumer session3_semaphore session4_shared_memory

.PHONY: all clean run1 run2 run3 run4

all: $(TARGETS)

session1_mutex: session1_mutex.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

session2_producer_consumer: session2_producer_consumer.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

session3_semaphore: session3_semaphore.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

session4_shared_memory: session4_shared_memory.c
	$(CC) $(CFLAGS) -o $@ $<

# Convenience run targets
run1: session1_mutex
	./session1_mutex

run2: session2_producer_consumer
	./session2_producer_consumer

run3: session3_semaphore
	./session3_semaphore

run4: session4_shared_memory
	./session4_shared_memory

clean:
	rm -f $(TARGETS)
	# Remove any leftover System V shared memory / semaphores
	-ipcs -m | awk '/0x1234/{print $$2}' | xargs -r ipcrm -m
	-ipcs -s | awk '/0x5678/{print $$2}' | xargs -r ipcrm -s
