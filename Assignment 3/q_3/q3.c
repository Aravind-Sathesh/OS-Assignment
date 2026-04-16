#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define READERS 4
#define WRITERS 2
#define READER_LOOPS 10
#define WRITER_LOOPS 10

static int shared_resource = 0;
static int active_readers = 0;
static int waiting_writers = 0;

static sem_t resource_sem;
static sem_t read_try_sem;
static sem_t reader_count_sem;
static sem_t writer_count_sem;

static unsigned int make_seed(int id, int salt) {
    return (unsigned int)time(NULL) ^ (unsigned int)(id * 3571 + salt * 1009);
}

static void sleep_ms(int ms) {
    struct timespec req;
    req.tv_sec = ms / 1000;
    req.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&req, NULL);
}

static void *reader_thread(void *arg) {
    int id = *(int *)arg;
    unsigned int seed = make_seed(id, 1);

    for (int i = 0; i < READER_LOOPS; i++) {
        int readers_now;
        int value_now;

        sem_wait(&read_try_sem);
        sem_wait(&reader_count_sem);
        active_readers++;
        if (active_readers == 1) {
            sem_wait(&resource_sem);
        }
        readers_now = active_readers;
        value_now = shared_resource;
        sem_post(&reader_count_sem);
        sem_post(&read_try_sem);

        printf("[Reader %d] Reading resource: %d (Active Readers: %d)\n", id, value_now, readers_now);
        fflush(stdout);
        sleep_ms((int)(rand_r(&seed) % 1001));

        sem_wait(&reader_count_sem);
        active_readers--;
        if (active_readers == 0) {
            sem_post(&resource_sem);
        }
        sem_post(&reader_count_sem);

        sleep_ms((int)(rand_r(&seed) % 3001));
    }

    return NULL;
}

static void *writer_thread(void *arg) {
    int id = *(int *)arg;
    unsigned int seed = make_seed(id, 2);

    for (int i = 0; i < WRITER_LOOPS; i++) {
        sem_wait(&writer_count_sem);
        waiting_writers++;
        if (waiting_writers == 1) {
            sem_wait(&read_try_sem);
        }
        sem_post(&writer_count_sem);

        sem_wait(&resource_sem);
        shared_resource += 5;
        printf("[Writer %d] Writing to resource: %d\n", id, shared_resource);
        fflush(stdout);
        sleep_ms((int)(rand_r(&seed) % 1501));
        sem_post(&resource_sem);

        sem_wait(&writer_count_sem);
        waiting_writers--;
        if (waiting_writers == 0) {
            sem_post(&read_try_sem);
        }
        sem_post(&writer_count_sem);

        sleep_ms((int)(rand_r(&seed) % 5001));
    }

    return NULL;
}

int main(void) {
    pthread_t readers[READERS];
    pthread_t writers[WRITERS];
    int reader_ids[READERS];
    int writer_ids[WRITERS];

    sem_init(&resource_sem, 0, 1);
    sem_init(&read_try_sem, 0, 1);
    sem_init(&reader_count_sem, 0, 1);
    sem_init(&writer_count_sem, 0, 1);

    for (int i = 0; i < READERS; i++) {
        reader_ids[i] = i + 1;
        pthread_create(&readers[i], NULL, reader_thread, &reader_ids[i]);
    }

    for (int i = 0; i < WRITERS; i++) {
        writer_ids[i] = i + 1;
        pthread_create(&writers[i], NULL, writer_thread, &writer_ids[i]);
    }

    for (int i = 0; i < READERS; i++) {
        pthread_join(readers[i], NULL);
    }

    for (int i = 0; i < WRITERS; i++) {
        pthread_join(writers[i], NULL);
    }

    sem_destroy(&resource_sem);
    sem_destroy(&read_try_sem);
    sem_destroy(&reader_count_sem);
    sem_destroy(&writer_count_sem);

    return 0;
}
