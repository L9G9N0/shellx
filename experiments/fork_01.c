#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

int main(){

    pid_t pid ;

    printf("Hello Universe ! My PID before calling fork is  %d\n", getpid()); 
    printf("Hello Universe! I am the PPID %d\n", getppid());
    printf("Hello Universe! I am the return value  %d\n",pid);
    
    pid=fork();

    if(pid<0){
        printf("Fork Failed");
        return 1;
    }
    
    else if(pid==0){
        printf("child process\n");
          printf("Hello Universe ! My PID  calling fork is  %d\n", getpid()); 
    printf("Hello Universe! I am the PPID %d\n", getppid());
    printf("Hello Universe!  I am the return value %d\n",pid);
    
    }else {
        printf("parent process\n");
             printf("Hello Universe ! My PID calling fork is  %d\n", getpid()); 
    printf("Hello Universe! I am the PPID %d\n", getppid());
    printf("Hello Universe!  I am the return value %d\n",pid);
    
    }


   
    return 0;
}