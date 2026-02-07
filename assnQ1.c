#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>

#define SIZE 8

int main() {
    int n;
    printf("Enter n: ");
    scanf("%d", &n);

    int arr[SIZE] = {3, 15, 4, 6, 7, 17, 9, 2};
    int visited[SIZE] = {0};
    int visited_count = 0;

    srand(time(NULL));

    while (visited_count < SIZE) {

        int fd[2];
        pipe(fd);

        int index;
        do {
            index = rand() % SIZE;
        } while (visited[index] == 1);

        int x = arr[index];
        visited[index] = 1;
        visited_count++;

        pid_t pid = fork();

        if (pid == 0) {
            close(fd[1]); 

            int num;
            read(fd[0], &num, sizeof(num));

            printf("\nChild: Factors of %d: ", num);
            for (int i = 1; i <= num; i++) {
                if (num % i == 0) {
                    printf("%d ", i);
                }
            }
            printf("\n");

            sleep(time(NULL) % n);
            close(fd[0]);
            exit(0);
        }
        else {
            close(fd[0]);  
            write(fd[1], &x, sizeof(x));
            close(fd[1]);

            sleep(x % n);
            wait(NULL);  
        }
    }

    printf("\nAll numbers visited, Program terminating.\n");
    return 0;
}
