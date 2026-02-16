#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <signal.h>

int main()
{
    int n;
    printf("Enter n: ");
    scanf("%d", &n);

    int k;
    printf("Enter k: ");
    scanf("%d", &k);

    int r;
    printf("Enter r: ");
    scanf("%d", &r);

    int pipefd[2];

    if (pipe(pipefd) < 0)
    {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return 1;
    }
    else if (pid == 0)
    {
        // child process
        close(pipefd[1]); // read-only

        while (1)
        {
            for (int it = 0; it < r; it++)
            {
                int pspipe[2];
                if (pipe(pspipe) < 0)
                {
                    perror("pipe");
                    exit(1);
                }

                // Process 1 - Runs PS
                pid_t p1 = fork();
                if (p1 < 0)
                {
                    perror("fork");
                    exit(1);
                }
                if (p1 == 0)
                {
                    dup2(pspipe[1], STDOUT_FILENO);
                    close(pspipe[0]);
                    close(pspipe[1]);

                    execlp("ps", "ps", "aux", "--sort=-%mem", NULL);

                    perror("execlp ps");
                    exit(1);
                }

                // Process 2 - Runs HEAD
                pid_t p2 = fork();
                if (p2 < 0)
                {
                    perror("fork");
                    exit(1);
                }
                if (p2 == 0)
                {
                    dup2(pspipe[0], STDIN_FILENO);
                    close(pspipe[0]);
                    close(pspipe[1]);

                    char kbuf[16];
                    sprintf(kbuf, "%d", k + 1);
                    execlp("head", "head", "-n", kbuf, NULL);

                    perror("execlp head");
                    exit(1);
                }

                close(pspipe[0]);
                close(pspipe[1]);

                wait(NULL); // Process 1
                wait(NULL); // Process 2

                sleep(n);
            }

            // child waits for input from parent
            int cmd;
            if (read(pipefd[0], &cmd, sizeof(int)) <= 0)
                exit(0);

            if (cmd == -2)
                exit(0);
            else if (cmd == -1)
                continue;
            else
                kill(cmd, SIGKILL);
        }
    }
    else if (pid > 0)
    {
        // parent process
        close(pipefd[0]); // write-only

        while (1)
        {
            int to_be_killed;
            printf("Enter PID to kill [-1 to skip / -2 to exit]: ");
            fflush(stdout);
            scanf("%d", &to_be_killed);

            write(pipefd[1], &to_be_killed, sizeof(int));

            if (to_be_killed == -2)
                break;
        }

        close(pipefd[1]);
        wait(NULL);
    }

    return 0;
}