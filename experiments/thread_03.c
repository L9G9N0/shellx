#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

// Global variable - Data Segment me store hoga
int x = 10;

// Thread function
void *thread_function(void *arg) {
    (void)arg; // Unused parameter
    
    printf("[Child Thread] Modifying x...\n");
    x = 100; // Changing the global variable
    printf("[Child Thread] x = %d\n", x);
    
    return NULL;
}

int main() {
    pthread_t thread_id;

    printf("--- Shared Memory Concept Proof ---\n");
    
    // Step 1: Main thread prints initial value
    printf("[Main Thread]  Before thread creation, x = %d\n", x);

    // Step 2: Create thread
    if (pthread_create(&thread_id, NULL, thread_function, NULL) != 0) {
        perror("pthread_create failed");
        return 1;
    }

    // Step 3: Wait for thread to finish
    if (pthread_join(thread_id, NULL) != 0) {
        perror("pthread_join failed");
        return 1;
    }

    // Step 4: Main thread prints value after thread has finished
    printf("[Main Thread]  After thread join, x = %d\n", x);

    printf("\nExperiment Complete.\n");
    return 0;
}