#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define CHAIRS 5

typedef struct {
    int id;
    int arrival;
    int visits;
    int timeouts;
    int turnaways;
    int treated;
    int done;
    int waiting;
    int called;
} Patient;

static Patient *patients;
static int n, k, x, y;
static int waiting_count = 0;
static int completed = 0;

static pthread_mutex_t clinic_lock = PTHREAD_MUTEX_INITIALIZER;
static sem_t dentist_sleep;
static sem_t *patient_ready;

static void add_completion_if_needed(int pid) {
    if (!patients[pid].done) {
        patients[pid].done = 1;
        completed++;
        if (completed == n) {
            sem_post(&dentist_sleep);
        }
    }
}

static void *dentist_thread(void *arg) {
    (void)arg;

    while (1) {
        sem_wait(&dentist_sleep);

        while (1) {
            pthread_mutex_lock(&clinic_lock);

            if (completed == n) {
                pthread_mutex_unlock(&clinic_lock);
                return NULL;
            }

            int chosen = -1;
            for (int i = 0; i < n; i++) {
                if (patients[i].waiting && !patients[i].called && !patients[i].done) {
                    chosen = i;
                    break;
                }
            }

            if (chosen == -1) {
                pthread_mutex_unlock(&clinic_lock);
                break;
            }

            patients[chosen].called = 1;
            patients[chosen].waiting = 0;
            waiting_count--;

            pthread_mutex_unlock(&clinic_lock);

            sem_post(&patient_ready[chosen]);
            sleep(1);
        }
    }
}

static void *patient_thread(void *arg) {
    int pid = *(int *)arg;
    free(arg);

    sleep(patients[pid].arrival);

    while (1) {
        int should_retry = 0;
        int should_wake_dentist = 0;

        pthread_mutex_lock(&clinic_lock);

        if (patients[pid].done) {
            pthread_mutex_unlock(&clinic_lock);
            break;
        }

        if (patients[pid].visits >= x) {
            add_completion_if_needed(pid);
            pthread_mutex_unlock(&clinic_lock);
            break;
        }

        patients[pid].visits++;

        if (waiting_count == CHAIRS) {
            patients[pid].turnaways++;
            should_retry = 1;
        } else {
            waiting_count++;
            patients[pid].waiting = 1;
            patients[pid].called = 0;
            if (waiting_count == 1) {
                should_wake_dentist = 1;
            }
        }

        int reached_limit = (patients[pid].visits >= x);
        if (should_retry && reached_limit) {
            add_completion_if_needed(pid);
            should_retry = 0;
        }

        pthread_mutex_unlock(&clinic_lock);

        if (should_wake_dentist) {
            sem_post(&dentist_sleep);
        }

        if (should_retry) {
            sleep(y);
            continue;
        }

        struct timespec deadline;
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_sec += k;

        int rc = sem_timedwait(&patient_ready[pid], &deadline);
        if (rc == 0) {
            pthread_mutex_lock(&clinic_lock);
            patients[pid].treated = 1;
            add_completion_if_needed(pid);
            pthread_mutex_unlock(&clinic_lock);
            break;
        }

        if (errno == ETIMEDOUT) {
            int leave_and_retry = 0;

            pthread_mutex_lock(&clinic_lock);
            if (patients[pid].called) {
                patients[pid].treated = 1;
                add_completion_if_needed(pid);
                pthread_mutex_unlock(&clinic_lock);
                break;
            }

            if (patients[pid].waiting) {
                patients[pid].waiting = 0;
                if (waiting_count > 0) {
                    waiting_count--;
                }
                patients[pid].timeouts++;
                leave_and_retry = 1;
            }

            if (patients[pid].visits >= x) {
                add_completion_if_needed(pid);
                leave_and_retry = 0;
            }

            pthread_mutex_unlock(&clinic_lock);

            if (leave_and_retry) {
                sleep(y);
                continue;
            }

            break;
        }
    }

    return NULL;
}

int main(void) {
    FILE *fp = fopen("input.txt", "r");
    if (!fp) {
        perror("input.txt");
        return 1;
    }

    if (fscanf(fp, "%d %d %d %d", &n, &k, &x, &y) != 4 || n <= 0) {
        fclose(fp);
        fprintf(stderr, "Invalid input format\n");
        return 1;
    }

    patients = calloc((size_t)n, sizeof(Patient));
    patient_ready = calloc((size_t)n, sizeof(sem_t));
    pthread_t *threads = calloc((size_t)n, sizeof(pthread_t));
    if (!patients || !patient_ready || !threads) {
        fclose(fp);
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        int arrival;
        if (fscanf(fp, "%d", &arrival) != 1) {
            fclose(fp);
            fprintf(stderr, "Missing arrival time for patient %d\n", i + 1);
            return 1;
        }
        patients[i].id = i + 1;
        patients[i].arrival = arrival;
        sem_init(&patient_ready[i], 0, 0);
    }
    fclose(fp);

    sem_init(&dentist_sleep, 0, 0);

    pthread_t dentist;
    pthread_create(&dentist, NULL, dentist_thread, NULL);

    for (int i = 0; i < n; i++) {
        int *idx = malloc(sizeof(int));
        *idx = i;
        pthread_create(&threads[i], NULL, patient_thread, idx);
    }

    for (int i = 0; i < n; i++) {
        pthread_join(threads[i], NULL);
    }

    sem_post(&dentist_sleep);
    pthread_join(dentist, NULL);

    int treated_total = 0;
    int untreated_total = 0;

    printf("--- CLINIC REPORT ---\n");
    for (int i = 0; i < n; i++) {
        const char *status = patients[i].treated ? "TREATED" : "UNTREATED";
        if (patients[i].treated) {
            treated_total++;
        } else {
            untreated_total++;
        }
        printf("Patient %d - Status: %s | Visits: %d | Timeouts: %d | Turnaways: %d\n",
               patients[i].id,
               status,
               patients[i].visits,
               patients[i].timeouts,
               patients[i].turnaways);
    }

    printf("Total treated: %d\n", treated_total);
    printf("Total untreated: %d\n", untreated_total);

    for (int i = 0; i < n; i++) {
        sem_destroy(&patient_ready[i]);
    }
    sem_destroy(&dentist_sleep);

    free(patients);
    free(patient_ready);
    free(threads);

    return 0;
}
