#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define MAX_SIZE 1024

int global_array[MAX_SIZE];
int temp_array[MAX_SIZE];
int total_size;

struct thread_result {
    int thread_id;
    double average;
    int minimum;
    int maximum;
};

struct thread_params {
    int thread_id;
    int start_index;
    int segment_size;
};

int compare(const void *a, const void *b) {
    return (*(int *)a - *(int *)b);
}

int isPowerOfTwo(int x) {
    return x && !(x & (x - 1));
}

void* worker(void* arg) {
    struct thread_params *params = (struct thread_params*)arg;

    int start = params->start_index;
    int size  = params->segment_size;

    struct thread_result *result = malloc(sizeof(struct thread_result));

    result->thread_id = params->thread_id;

    qsort(&global_array[start], size, sizeof(int), compare);

    int sum = 0;
    int min = global_array[start];
    int max = global_array[start];

    for (int i = 0; i < size; i++) {
        int val = global_array[start + i];
        sum += val;
        if (val < min) min = val;
        if (val > max) max = val;
    }

    result->average = (double)sum / size;
    result->minimum = min;
    result->maximum = max;

    pthread_exit(result);
}

void merge(int left, int mid, int right) {
    int i = left, j = mid, k = left;

    while (i < mid && j < right) {
        if (global_array[i] <= global_array[j])
            temp_array[k++] = global_array[i++];
        else
            temp_array[k++] = global_array[j++];
    }
    while (i < mid)  temp_array[k++] = global_array[i++];
    while (j < right) temp_array[k++] = global_array[j++];

    for (int x = left; x < right; x++)
        global_array[x] = temp_array[x];
}

int main() {
    int m;
    int n = 4;            // Array size = 2^n = 16 (fixed per sample)
    total_size = 1 << n;  // 16

    printf("Enter number of segments: ");
    scanf("%d", &m);

    // FIX: upper bound is n (not total_size), per the problem spec
    if (!isPowerOfTwo(m) || m < 2 || m > n) {
        printf("Invalid input! m must be a power of 2 and 2 <= m <= %d.\n", n);
        return 1;
    }

    int sample[] = {11,27,12,31,5,42,10,22,8,67,52,17,36,75,28,51};
    for (int i = 0; i < total_size; i++)
        global_array[i] = sample[i];

    printf("Initial Unsorted Array: ");
    for (int i = 0; i < total_size; i++)
        printf("%d ", global_array[i]);
    printf("\n");

    // FIX: use malloc instead of VLAs for runtime-sized arrays
    pthread_t           *threads = malloc(m * sizeof(pthread_t));
    struct thread_params *params  = malloc(m * sizeof(struct thread_params));
    struct thread_result **results = malloc(m * sizeof(struct thread_result*));

    int segment_size = total_size / m;

    for (int i = 0; i < m; i++) {
        params[i].thread_id    = i;
        params[i].start_index  = i * segment_size;
        params[i].segment_size = segment_size;
        pthread_create(&threads[i], NULL, worker, &params[i]);
    }

    for (int i = 0; i < m; i++)
        pthread_join(threads[i], (void**)&results[i]);

    printf("\n--- Worker Thread Stats ---\n");

    double global_sum = 0;
    int global_min = results[0]->minimum;
    int global_max = results[0]->maximum;

    for (int i = 0; i < m; i++) {
        printf("Thread %d: Avg = %.2f | Min = %d | Max = %d\n",
               results[i]->thread_id,
               results[i]->average,
               results[i]->minimum,
               results[i]->maximum);

        global_sum += results[i]->average * segment_size;

        if (results[i]->minimum < global_min) global_min = results[i]->minimum;
        if (results[i]->maximum > global_max) global_max = results[i]->maximum;
    }

    double global_avg = global_sum / total_size;

    // Merge sorted segments
    int current_size = segment_size;
    while (current_size < total_size) {
        for (int i = 0; i < total_size; i += 2 * current_size) {
            int left  = i;
            int mid   = i + current_size;
            int right = i + 2 * current_size;
            if (mid < total_size) {
                if (right > total_size) right = total_size;
                merge(left, mid, right);
            }
        }
        current_size *= 2;
    }

    // FIX: correct header to match assignment spec
    printf("\n--- Global Statistics ---\n");
    printf("Global Average: %.2f\n", global_avg);
    printf("Global Minimum: %d\n",   global_min);
    printf("Global Maximum: %d\n",   global_max);

    printf("\nFinal Sorted Array: ");
    for (int i = 0; i < total_size; i++)
        printf("%d ", global_array[i]);
    printf("\n");

    // FIX: free all malloc'd memory
    for (int i = 0; i < m; i++)
        free(results[i]);   // each thread_result malloc'd in worker()

    free(threads);
    free(params);
    free(results);

    return 0;
}
