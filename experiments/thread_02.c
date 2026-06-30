#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h> // getpid() ke liye

// Child Thread Function
void *thread_function(void *arg) {
    (void)arg;
    
    // Casting pthread_t to unsigned long for printing
    printf("[Child Thread] PID: %d\n", getpid());
    printf("[Child Thread] Thread ID: %lu\n", (unsigned long)pthread_self());
    
    return NULL;
}

int main() {
    pthread_t thread_id;

    printf("--- Thread Concept Proof ---\n");
    
    // Main Thread Info
    printf("[Main Thread]  PID: %d\n", getpid());
    printf("[Main Thread]  Thread ID: %lu\n", (unsigned long)pthread_self());
    
    printf("\nCreating child thread...\n\n");

    if (pthread_create(&thread_id, NULL, thread_function, NULL) != 0) {
        perror("pthread_create failed");
        return 1;
    }

    if (pthread_join(thread_id, NULL) != 0) {
        perror("pthread_join failed");
        return 1;
    }

    printf("\nExperiment Complete.\n");
    return 0;
}