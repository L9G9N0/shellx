#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

// Ye wo function hai jo naya thread execute karega
void *thread_function(void *arg) {
    // Suppress unused parameter warning
    (void)arg; 
    
    printf("I am child thread\n");
    
    // Thread terminate aur return
    return NULL;
}

int main() {
    pthread_t thread_id;

    printf("I am main thread\n");

    // Naya thread create karna
    // Parameters: thread_id pointer, attributes (NULL = default), function pointer, arguments (NULL)
    if (pthread_create(&thread_id, NULL, thread_function, NULL) != 0) {
        perror("pthread_create failed");
        return 1;
    }

    // Main thread ko wait karwana taaki child thread pehle finish ho jaye
    if (pthread_join(thread_id, NULL) != 0) {
        perror("pthread_join failed");
        return 1;
    }

    printf("Thread finished\n");

    return 0;
}