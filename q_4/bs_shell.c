#include <sys/wait.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h> 
#include <errno.h>
#include <limits.h>
#include <signal.h>


#define RL_BUFSIZE 1024 // read line buffer size
#define TOK_BUFSIZE 64
#define TOK_DELIM " \t\r\n\a"
#define INITIAL_FREQ 800

int sc_help(char** args);
int sc_exit(char** args);
int sc_get_freq(char** args);
int sc_set_freq(char** args);

int freq;

// argument and function name mapping.
char *builtin_str[] = {
    "help",
    "set_freq",
    "get_freq",
    "quit"
};

int (*builtin_func[]) (char **) = {
    &sc_help,
    &sc_set_freq,
    &sc_get_freq,
    &sc_exit
};

int sc_num_builtins(){
    return ( (sizeof(builtin_str)) / sizeof(char*) );
}

int sc_set_freq(char** args){
    if(args[1]==NULL){
        fprintf(stderr , "station-controller: ERROR : expected argument to \"set_freq\"\n");
    } else {
        char *endptr;
        errno = 0;

        long val = strtol(args[1], &endptr, 10);

        if (endptr == args[1] || (*endptr != '\0') || (errno == ERANGE && (val == LONG_MAX || val == LONG_MIN)) || val<=0) {
            fprintf(stderr , "station-controller: ERROR: Value should be a positive integer.\n");
            return 1;
        }
        if (val > 0) {
            freq = val;
            printf("Set base carrier frequency to %d.\n" , freq);
            return 1;
        }
        return 1;
    }
    return 1;
}

int sc_get_freq(char **args) {
    printf("Current base station carrier frequency = %d.\n" , freq);
    return 1;
}

int sc_help(char **args) {
    int i;
    printf("THE STATION CONTROLLER : \n");
    printf("Type program names and arguments, and hit enter.\n");
    printf("The following are built in:\n");

    for (i = 0; i < sc_num_builtins(); i++) {
        printf("  %s\n", builtin_str[i]);
    }
    printf("  ping <address>\n");
    printf("  top\n");
    return 1;
}


int sc_exit(char** args){
    return 0;
}

// to launch regular commands
int launch(char** args){
    pid_t pid, wpid;
    int status;

    pid = fork();
    if(pid==0){
        // child process
        // program name and array of string arguments.
        // p : lets OS search for program name in path.
        if(execvp(args[0] , args) == -1){ 
            perror("station-controller");
        }
        exit(EXIT_FAILURE);
    } else if(pid<0){
        // error forking
        perror("station-controller");
    } else {
        // parent process
        do{
            wpid = waitpid(pid, &status, WUNTRACED);
        } while(!WIFEXITED(status) && !WIFSIGNALED(status));
    }
    return 1;
}

int execute(char** args){
    int i;
    if(args[0]==NULL){
        return 1;
    } 
    for(int i=0;i<sc_num_builtins();i++){
        if(strcmp(args[0] , builtin_str[i]) == 0){
            return (*builtin_func[i])(args);
        }
    }
    if(strcmp(args[0], "top")==0){
        launch(args);
    }
    else if(strcmp(args[0], "ping")==0){
        if(args[1]==NULL){
            fprintf(stderr , "station-controller: ERROR : Missing address for \"ping\".\n");
            return 1;
        }
        char* ping_args[5];
        ping_args[0] = "ping";
        ping_args[1] = "-c";
        ping_args[2] = "4";
        ping_args[3] = args[1];   // address
        ping_args[4] = NULL;
        launch(ping_args);
    }
    else{
        fprintf(stderr , "station-controller: ERROR : Command not supported.\n");
    }
}

char** split_line(char* line){
    int bufsize = TOK_BUFSIZE;
    int position = 0;
    char **tokens = malloc(bufsize * sizeof(char*));
    char *token;

    if(!tokens){
        fprintf(stderr , "station-controller: ERROR : Allocation error.\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line , TOK_DELIM);
    while(token!=NULL){
        tokens[position] = token;
        position++;
        if(position >= bufsize){
            bufsize += TOK_BUFSIZE;
            tokens = realloc(tokens , bufsize * sizeof(char*));
            if(!tokens){
                fprintf(stderr , "station-controller: ERROR : Allocation error.\n");
                exit(EXIT_FAILURE);
            }
        }
        token = strtok(NULL , TOK_DELIM); // successive calls have NULL arg
    }
    tokens[position] = NULL;
    return tokens;
}

char* read_line(){
    int position = 0;
    int bufsize = RL_BUFSIZE;
    char* buffer = malloc(sizeof(char) * bufsize);
    int c;

    if(!buffer){
        fprintf(stderr , "station-controller: ERROR : Allocation error.\n");
        exit(EXIT_FAILURE);
    }

    while(1){
        c = getchar(); // read a char , store as int ( to check with EOF )
        // if EOF : replace c with null char and return
        if(c==EOF || c=='\n'){
            buffer[position] = '\0';
            return buffer;
        } else {
            buffer[position] = c;
        }
        position++;
        if(position >= bufsize){
            fprintf(stderr , "station-controller: ERROR : Input exceeds max value of 1023 characters.\n");
        }
    }
}

// read -> parse -> execute
void loop(void){
    char *line;
    char **args;
    int status;

    do{
        printf("station-controller$ ");
        line = read_line(); // read
        args = split_line(line); // parse
        status = execute(args); // execute

        free(line);
        free(args);
    } while(status);
}

void sigint_handler(int sig){
    freq = INITIAL_FREQ;
    printf("\n[WARNING] Carrier Interrupt Signal Received, reset frequency to default safe mode(%d MHz), continue normal operation\n", INITIAL_FREQ);
    printf("station-controller$ ");
    fflush(stdout);
}

void init(){
    freq = INITIAL_FREQ;
    signal(SIGINT, sigint_handler);
}

int main(int argc , char **argv){
    init();
    loop();
    return EXIT_SUCCESS;
}