#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <time.h>
#include "cpu_bound.c"

int main() {
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < 8; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            cpu_bound_task();
            exit(0);
        }
    }

    for (int i = 0; i < 8; i++) wait(NULL);

    clock_gettime(CLOCK_MONOTONIC, &end);

    struct rusage usage;
    getrusage(RUSAGE_CHILDREN, &usage);

    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Involuntary Context Switches: %ld\n", usage.ru_nivcsw);
    printf("Voluntary Context Switches:   %ld\n", usage.ru_nvcsw);
    printf("Total Elapsed Time:           %.2fs\n", elapsed);

    return 0;
}