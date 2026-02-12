// mygrep.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_INPUT 1024

void error_exit(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s pattern file1 [file2 ...]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int pipe1[2], pipe2[2], pipe3[2];

    if (pipe(pipe1) == -1) error_exit("pipe1");
    if (pipe(pipe2) == -1) error_exit("pipe2");
    if (pipe(pipe3) == -1) error_exit("pipe3");

    /* -------- grep -------- */
    pid_t pid1 = fork();
    if (pid1 == -1) error_exit("fork grep");

    if (pid1 == 0) {
        dup2(pipe1[1], STDOUT_FILENO);

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);

        char *grep_args[argc + 3];
        grep_args[0] = "grep";
        grep_args[1] = "-n";
        grep_args[2] = argv[1];

        for (int i = 2; i < argc; i++)
            grep_args[i + 1] = argv[i];

        grep_args[argc + 1] = NULL;

        execvp("grep", grep_args);
        error_exit("exec grep");
    }

    /* -------- cut -------- */
    pid_t pid2 = fork();
    if (pid2 == -1) error_exit("fork cut");

    if (pid2 == 0) {
        dup2(pipe1[0], STDIN_FILENO);
        dup2(pipe2[1], STDOUT_FILENO);

        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);

        char *cut_args[] = {"cut", "-d:", "-f2", NULL};
        execvp("cut", cut_args);
        error_exit("exec cut");
    }

    /* -------- sort -------- */
    pid_t pid3 = fork();
    if (pid3 == -1) error_exit("fork sort");

    if (pid3 == 0) {
        dup2(pipe2[0], STDIN_FILENO);
        dup2(pipe3[1], STDOUT_FILENO);

        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);

        char *sort_args[] = {"sort", "-n", NULL};
        execvp("sort", sort_args);
        error_exit("exec sort");
    }

    /* -------- uniq -------- */
    pid_t pid4 = fork();
    if (pid4 == -1) error_exit("fork uniq");

    if (pid4 == 0) {
        dup2(pipe3[0], STDIN_FILENO);

        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);

        char *uniq_args[] = {"uniq", NULL};
        execvp("uniq", uniq_args);
        error_exit("exec uniq");
    }

    /* -------- parent -------- */
    close(pipe1[0]); close(pipe1[1]);
    close(pipe2[0]); close(pipe2[1]);
    close(pipe3[0]); close(pipe3[1]);

    wait(NULL);
    wait(NULL);
    wait(NULL);
    wait(NULL);

    return 0;
}
