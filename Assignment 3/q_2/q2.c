#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define ROVERS 5
#define EMERGENCY_LEVEL 20
#define INITIAL_BATTERY 50
#define MAX_MISSIONS 8

typedef enum {
    EXPLORING,
    WAITING,
    CHARGING,
    STRANDED
} RoverState;

typedef struct {
    int id;
    int battery;
    int waiting;
    RoverState state;
    unsigned int seed;
} Rover;

static Rover rover[ROVERS];
static pthread_mutex_t hub_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t hub_cv = PTHREAD_COND_INITIALIZER;

static int left(int i) {
    return (i + ROVERS - 1) % ROVERS;
}

static int right(int i) {
    return (i + 1) % ROVERS;
}

static int is_emergency(int i) {
    return rover[i].battery > 0 && rover[i].battery < EMERGENCY_LEVEL;
}

static int emergency_waiting_exists(void) {
    for (int i = 0; i < ROVERS; i++) {
        if (rover[i].waiting && is_emergency(i)) {
            return 1;
        }
    }
    return 0;
}

static int can_charge(int i) {
    if (rover[left(i)].state == CHARGING || rover[right(i)].state == CHARGING) {
        return 0;
    }

    if (!is_emergency(i) && emergency_waiting_exists()) {
        return 0;
    }

    return 1;
}

static void log_state(int id, const char *msg) {
    printf("[Rover %d] %s | Battery: %d%%\n", id, msg, rover[id].battery);
    fflush(stdout);
}

static int timed_wait_one_second(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 1;
    return pthread_cond_timedwait(&hub_cv, &hub_lock, &ts);
}

static void mark_stranded(int id) {
    rover[id].battery = 0;
    rover[id].state = STRANDED;
    rover[id].waiting = 0;
    log_state(id, "CRITICAL FAILURE: Stranded");
    pthread_cond_broadcast(&hub_cv);
}

static void *rover_thread(void *arg) {
    int id = *(int *)arg;

    for (int mission = 0; mission < MAX_MISSIONS; mission++) {
        int explore_for = (rand_r(&rover[id].seed) % 5) + 1;

        pthread_mutex_lock(&hub_lock);
        if (rover[id].state == STRANDED) {
            pthread_mutex_unlock(&hub_lock);
            return NULL;
        }
        rover[id].state = EXPLORING;
        log_state(id, "Exploring");
        pthread_mutex_unlock(&hub_lock);

        for (int s = 0; s < explore_for; s++) {
            sleep(1);
            pthread_mutex_lock(&hub_lock);
            rover[id].battery -= 10;
            if (rover[id].battery <= 0) {
                mark_stranded(id);
                pthread_mutex_unlock(&hub_lock);
                return NULL;
            }
            pthread_mutex_unlock(&hub_lock);
        }

        pthread_mutex_lock(&hub_lock);
        rover[id].state = WAITING;
        rover[id].waiting = 1;
        log_state(id, "is waiting for cables");
        if (is_emergency(id)) {
            log_state(id, "ENTERING EMERGENCY STATE");
        }
        struct timespec last_wait_tick;
        clock_gettime(CLOCK_MONOTONIC, &last_wait_tick);

        while (!can_charge(id)) {
            timed_wait_one_second();

            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);

            long elapsed = now.tv_sec - last_wait_tick.tv_sec;
            while (elapsed > 0 && rover[id].state != STRANDED) {
                rover[id].battery -= 5;
                if (rover[id].battery <= 0) {
                    mark_stranded(id);
                    pthread_mutex_unlock(&hub_lock);
                    return NULL;
                }
                last_wait_tick.tv_sec++;
                elapsed--;
            }
        }

        rover[id].waiting = 0;
        rover[id].state = CHARGING;
        log_state(id, "is charging");
        pthread_mutex_unlock(&hub_lock);

        int charge_for = (rand_r(&rover[id].seed) % 3) + 1;
        for (int s = 0; s < charge_for; s++) {
            sleep(1);
            pthread_mutex_lock(&hub_lock);
            rover[id].battery += 15;
            if (rover[id].battery > 100) {
                rover[id].battery = 100;
            }
            pthread_mutex_unlock(&hub_lock);
        }

        pthread_mutex_lock(&hub_lock);
        if (rover[id].state != STRANDED) {
            log_state(id, "finished charging");
        }
        pthread_cond_broadcast(&hub_cv);
        pthread_mutex_unlock(&hub_lock);
    }

    pthread_mutex_lock(&hub_lock);
    if (rover[id].state != STRANDED) {
        log_state(id, "Mission limit reached, shutting down thread");
    }
    pthread_mutex_unlock(&hub_lock);

    return NULL;
}

int main(void) {
    pthread_t threads[ROVERS];
    int ids[ROVERS];

    srand((unsigned int)time(NULL));

    for (int i = 0; i < ROVERS; i++) {
        rover[i].id = i;
        rover[i].battery = INITIAL_BATTERY;
        rover[i].waiting = 0;
        rover[i].state = EXPLORING;
        rover[i].seed = (unsigned int)time(NULL) ^ (unsigned int)(i * 7919);
        ids[i] = i;
        pthread_create(&threads[i], NULL, rover_thread, &ids[i]);
    }

    for (int i = 0; i < ROVERS; i++) {
        pthread_join(threads[i], NULL);
    }

    return 0;
}
