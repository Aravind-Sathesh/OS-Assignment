#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {

    if (argc < 3) {
        printf("Usage: %s pattern file1 [file2 ...]\n", argv[0]);
        return 1;
    }

    int p1[2], p2[2], p3[2];

    pipe(p1);
    pipe(p2);
    pipe(p3);

    // -------- grep process --------
    if (fork() == 0) {

        dup2(p1[1], 1);

        close(p1[0]);
        close(p2[0]); close(p2[1]);
        close(p3[0]); close(p3[1]);

        char *grep_args[argc + 2];
        grep_args[0] = "grep";
        grep_args[1] = "-n";
        grep_args[2] = argv[1];

        for (int i = 2; i < argc; i++)
            grep_args[i + 1] = argv[i];

        grep_args[argc + 1] = NULL;

        execvp("grep", grep_args);
        perror("grep failed");
        exit(1);
    }

    // -------- cut process --------
    if (fork() == 0) {

        dup2(p1[0], 0);
        dup2(p2[1], 1);

        close(p1[1]);
        close(p2[0]);
        close(p3[0]); close(p3[1]);

        char *cut_args[] = {"cut", "-d:", "-f2", NULL};
        execvp("cut", cut_args);
        perror("cut failed");
        exit(1);
    }

    // -------- sort process --------
    if (fork() == 0) {

        dup2(p2[0], 0);
        dup2(p3[1], 1);

        close(p1[0]); close(p1[1]);
        close(p2[1]);
        close(p3[0]);

        char *sort_args[] = {"sort", "-n", NULL};
        execvp("sort", sort_args);
        perror("sort failed");
        exit(1);
    }

    // -------- uniq process --------
    if (fork() == 0) {

        dup2(p3[0], 0);

        close(p1[0]); close(p1[1]);
        close(p2[0]); close(p2[1]);
        close(p3[1]);

        char *uniq_args[] = {"uniq", NULL};
        execvp("uniq", uniq_args);
        perror("uniq failed");
        exit(1);
    }

    // parent closes everything
    close(p1[0]); close(p1[1]);
    close(p2[0]); close(p2[1]);
    close(p3[0]); close(p3[1]);

    for (int i = 0; i < 4; i++)
        wait(NULL);

    return 0;
}
