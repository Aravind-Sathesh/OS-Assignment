#include<sys/syscall.h>
#include<stdlib.h>
#include<stdio.h>
#include<unistd.h>

long myfork(void){
    return syscall(467);
}
void myfork_test(){
    long result = myfork();
    printf("\nHello myfork\n");
    return;
}

int main(){
    myfork_test();
    return EXIT_SUCCESS;
}
