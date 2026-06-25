/*
 * CSC 308 - Operating Systems | Week 8
 * Practical Session 4: Shared Memory Programming
 *
 * Objective: Implement inter-process communication using shared memory
 *
 * Steps:
 *   1. Use shmget()  to create a shared memory segment
 *   2. Use shmat()   to attach memory in both parent and child processes
 *   3. Write data from one process, read from another
 *   4. Use semaphores to synchronize access to shared memory
 *   5. Clean up with shmdt() and shmctl(IPC_RMID)
 *
 * Applications: Database servers, Web servers, Scientific computing,
 *               Real-time systems
 *
 * Note: Shared memory + semaphores = the foundation of high-performance
 *       IPC in Linux.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <errno.h>

/* ── Shared memory layout ── */
#define SHM_KEY   0x1234
#define SEM_KEY   0x5678
#define MSG_SIZE  256
#define NUM_MSGS  5

typedef struct {
    char    messages[NUM_MSGS][MSG_SIZE];
    int     write_index;   /* next slot to write          */
    int     read_index;    /* next slot to read           */
    int     count;         /* messages available to read  */
} SharedData;

/* ── Semaphore helpers (System V semaphores) ── */
/*
 *  Semaphore layout (3 semaphores in the set):
 *    [0] mutex  – binary lock for SharedData access  (init=1)
 *    [1] empty  – count of free slots                (init=NUM_MSGS)
 *    [2] full   – count of filled slots              (init=0)
 */
#define SEM_MUTEX  0
#define SEM_EMPTY  1
#define SEM_FULL   2

static void sem_op(int semid, int sem_num, int op) {
    struct sembuf sb = { .sem_num = sem_num, .sem_op = op, .sem_flg = 0 };
    if (semop(semid, &sb, 1) == -1) {
        perror("semop");
        exit(EXIT_FAILURE);
    }
}
#define SEM_WAIT(id, n)  sem_op(id, n, -1)
#define SEM_POST(id, n)  sem_op(id, n,  1)

/* ── Step 1 & 2: create / attach shared memory ── */
static int create_shm(SharedData **data) {
    int shmid = shmget(SHM_KEY, sizeof(SharedData), IPC_CREAT | 0666);
    if (shmid == -1) { perror("shmget"); exit(EXIT_FAILURE); }

    *data = (SharedData *)shmat(shmid, NULL, 0);
    if (*data == (void *)-1) { perror("shmat"); exit(EXIT_FAILURE); }

    memset(*data, 0, sizeof(SharedData));
    return shmid;
}

static int get_shm(SharedData **data) {
    int shmid = shmget(SHM_KEY, sizeof(SharedData), 0666);
    if (shmid == -1) { perror("shmget (child)"); exit(EXIT_FAILURE); }

    *data = (SharedData *)shmat(shmid, NULL, 0);
    if (*data == (void *)-1) { perror("shmat (child)"); exit(EXIT_FAILURE); }
    return shmid;
}

/* ── Step 4: create semaphore set ── */
static int create_sems(void) {
    int semid = semget(SEM_KEY, 3, IPC_CREAT | 0666);
    if (semid == -1) { perror("semget"); exit(EXIT_FAILURE); }

    /* Initialise values */
    semctl(semid, SEM_MUTEX, SETVAL, 1);
    semctl(semid, SEM_EMPTY, SETVAL, NUM_MSGS);
    semctl(semid, SEM_FULL,  SETVAL, 0);
    return semid;
}

/* ── Writer process (parent) ── */
static void writer_process(SharedData *data, int semid) {
    printf("[PARENT/WRITER] PID=%d  Writing %d messages to shared memory...\n\n",
           getpid(), NUM_MSGS);

    const char *msgs[] = {
        "Hello from the parent process!",
        "Shared memory is fast IPC.",
        "No kernel involvement after setup.",
        "Used in databases and web servers.",
        "Last message — cleanup follows."
    };

    for (int i = 0; i < NUM_MSGS; i++) {
        SEM_WAIT(semid, SEM_EMPTY);   /* wait for free slot  */
        SEM_WAIT(semid, SEM_MUTEX);   /* lock                */

        int idx = data->write_index;
        strncpy(data->messages[idx], msgs[i], MSG_SIZE - 1);
        data->write_index = (idx + 1) % NUM_MSGS;
        data->count++;
        printf("[PARENT] Wrote  slot[%d]: \"%s\"\n", idx, msgs[i]);

        SEM_POST(semid, SEM_MUTEX);   /* unlock              */
        SEM_POST(semid, SEM_FULL);    /* signal reader       */

        usleep(100000);   /* 0.1 s — let reader keep up */
    }
    printf("[PARENT] All messages written.\n");
}

/* ── Reader process (child) ── */
static void reader_process(void) {
    SharedData *data;
    get_shm(&data);

    int semid = semget(SEM_KEY, 3, 0666);
    if (semid == -1) { perror("semget (child)"); exit(EXIT_FAILURE); }

    printf("[CHILD /READER] PID=%d  Reading %d messages from shared memory...\n\n",
           getpid(), NUM_MSGS);

    for (int i = 0; i < NUM_MSGS; i++) {
        SEM_WAIT(semid, SEM_FULL);    /* wait for an item    */
        SEM_WAIT(semid, SEM_MUTEX);   /* lock                */

        int idx = data->read_index;
        char buf[MSG_SIZE];
        strncpy(buf, data->messages[idx], MSG_SIZE);
        data->read_index = (idx + 1) % NUM_MSGS;
        data->count--;
        printf("[CHILD ] Read   slot[%d]: \"%s\"\n", idx, buf);

        SEM_POST(semid, SEM_MUTEX);   /* unlock              */
        SEM_POST(semid, SEM_EMPTY);   /* signal writer       */

        usleep(150000);   /* 0.15 s */
    }
    printf("[CHILD ] All messages read.\n");

    /* Step 5 (child side): detach */
    shmdt(data);
    exit(EXIT_SUCCESS);
}

int main(void) {
    printf("=== Practical Session 4: Shared Memory IPC ===\n");
    printf("Applications: Database servers, Web servers, Scientific computing,\n");
    printf("              Real-time systems\n\n");

    /* Step 1 & 2: create shared memory and attach in parent */
    SharedData *data;
    int shmid = create_shm(&data);

    /* Step 4: create semaphores */
    int semid = create_sems();

    /* Fork: child = reader, parent = writer */
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }

    if (pid == 0) {
        /* ── Child: reader ── */
        reader_process();   /* exits inside */
    }

    /* ── Parent: writer ── */
    writer_process(data, semid);

    /* Wait for child to finish */
    int status;
    waitpid(pid, &status, 0);

    /* Step 5: clean up */
    printf("\n[PARENT] Cleaning up shared memory and semaphores...\n");
    shmdt(data);
    shmctl(shmid, IPC_RMID, NULL);
    semctl(semid, 0, IPC_RMID);

    printf("[PARENT] Done. IPC resources released.\n");
    printf("\nNote: Shared memory + semaphores = the foundation of\n");
    printf("      high-performance IPC in Linux.\n");
    return 0;
}
