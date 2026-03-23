#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int sudoku[9][9];
int validity[27];
int heatmap[9][9];

void* check_row(void* arg) { // ROW
    int r = *(int*)arg;
    int seen[10] = {0};

    for (int c = 0; c < 9; c++) {
        int val = sudoku[r][c];
        if (val < 1 || val > 9 || seen[val]) {
            validity[r] = 0;
            pthread_exit(NULL);
        }
        seen[val] = 1;
    }
    validity[r] = 1;
    pthread_exit(NULL);
}

void* check_col(void* arg) { // COL
    int c = *(int*)arg;
    int seen[10] = {0};

    for (int r = 0; r < 9; r++) {
        int val = sudoku[r][c];
        if (val < 1 || val > 9 || seen[val]) {
            validity[9 + c] = 0;
            pthread_exit(NULL);
        }
        seen[val] = 1;
    }
    validity[9 + c] = 1;
    pthread_exit(NULL);
}

void* check_grid(void* arg) { // grid
    int g = *(int*)arg;
    int seen[10] = {0};

    int sr = (g / 3) * 3;
    int sc = (g % 3) * 3;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int val = sudoku[sr + i][sc + j];
            if (val < 1 || val > 9 || seen[val]) {
                validity[18 + g] = 0;
                pthread_exit(NULL);
            }
            seen[val] = 1;
        }
    }
    validity[18 + g] = 1;
    pthread_exit(NULL);
}

void* compute_heatmap(void* arg) {
    int r = *(int*)arg;

    for (int c = 0; c < 9; c++) {
        int grid = (r / 3) * 3 + (c / 3);

        int row_err = !validity[r];
        int col_err = !validity[9 + c];
        int grid_err = !validity[18 + grid];

        heatmap[r][c] = row_err + col_err + grid_err;
    }
    pthread_exit(NULL);
}


int main() {
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 9; j++)
            scanf("%d", &sudoku[i][j]);

    pthread_t threads[27];
    int idx[27];

    for (int i = 0; i < 9; i++) { // Create threads
        idx[i] = i;
        pthread_create(&threads[i], NULL, check_row, &idx[i]);

        idx[9 + i] = i;
        pthread_create(&threads[9 + i], NULL, check_col, &idx[9 + i]);

        idx[18 + i] = i;
        pthread_create(&threads[18 + i], NULL, check_grid, &idx[18 + i]);
    }

    for (int i = 0; i < 27; i++)
        pthread_join(threads[i], NULL);

    int valid = 1, count = 0;
    for (int i = 0; i < 27; i++) {
        if (validity[i]) count++;
        else valid = 0;
    }

    if (valid) {
        printf("VALID\n");
        return 0;
    } else {
        printf("INVALID\n");
    }

    printf("Validity Score: %.2f%%\n", (count / 27.0) * 100); // Validity

    // Compute and display the heatmap
    pthread_t hthreads[9];
    int row_id[9];

    for (int i = 0; i < 9; i++) {
        row_id[i] = i;
        pthread_create(&hthreads[i], NULL, compute_heatmap, &row_id[i]);
    }

    for (int i = 0; i < 9; i++)
        pthread_join(hthreads[i], NULL);

    printf("Error Heatmap:\n");
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++)
            printf("%d ", heatmap[i][j]);
        printf("\n");
    }

    return 0;
}
