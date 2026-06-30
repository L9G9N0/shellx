#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "../include/thread.h"

// Thread ko execute karne ke liye function
void *thread_function(void *arg) {
    char *command = (char *)arg;
    
    // Naye thread me system() call hoga
    system(command);
    
    return NULL;
}

void run_in_thread(char *full_command) {
    pthread_t thread_id;

    // Naya thread create karo aur full_command pass karo
    if (pthread_create(&thread_id, NULL, thread_function, (void *)full_command) != 0) {
        perror("pthread_create failed");
        return;
    }

    // Main thread (shell) wait karega jab tak ye process end nahi hota
    if (pthread_join(thread_id, NULL) != 0) {
        perror("pthread_join failed");
        return;
    }
}