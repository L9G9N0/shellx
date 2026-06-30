#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include "../include/shell.h"



int main(void){
    // direct buffer problem resolved setvbuf(stdout, NULL, _IONBF, 0); 
    start_shell();
    return 0;
}