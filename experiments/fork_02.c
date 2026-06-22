#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

int main(){

    pid_t pid ;
    int x=10;
    printf("Address of main = %p\n", main);
    printf("Hello Universe ! My PID before calling fork is  %d\n", getpid()); 
    
    printf("Hello Universe! I am the x  %d\n",x);
    printf("Hello Universe! I am the x memory address %p\n",(&x));
    
    pid=fork();
    sleep(2);
    if(pid<0){
        printf("Fork Failed");
        return 1;
    }
    
    else if(pid==0){
        printf("child process\n");
         printf("Address of main = %p\n", main);
        x=100;
         printf("Hello Universe ! My PID after calling fork is  %d\n", getpid()); 
         printf("Hello Universe! I am the x  %d\n",x);
        printf("Hello Universe! I am the x memory address %p\n",&x);
    
    }else {
            printf("parent process\n");
             printf("Address of main = %p\n", main);
            x=200;
            printf("Hello Universe ! My PID after calling fork is  %d\n", getpid()); 
         printf("Hello Universe! I am the x  %d\n",x);
        printf("Hello Universe! I am the x memory address %p\n",&x);
    
    }


   
    return 0;
}