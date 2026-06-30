#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include "../include/dispatcher.h"
#include "../include/builtin.h"
#include "../include/thread.h" // Naya header add kiya

int is_external_command(char *command) {
    char path[128];
    snprintf(path, sizeof(path), "./commands/%s", command);
    return (access(path, X_OK) == 0); 
}

void dispatch_command(int argc, char **tokens) {
    if (tokens == NULL || tokens[0] == NULL) return;

    // 1. Thread mode detection ("&t" check)
    int is_thread_mode = 0;
    size_t len = strlen(tokens[0]);
    
    // Manually check if string is at least 2 chars long and ends with "&t"
    if (len >= 2 && tokens[0][len-2] == '&' && tokens[0][len-1] == 't') {
        is_thread_mode = 1;
        tokens[0][len-2] = '\0'; // Remove "&t" by terminating the string early
    }

    // 2. Built-in check
    if (strcmp(tokens[0], "pwd") == 0) {
        builtin_pwd(argc, tokens);
        return;
    } else if (strcmp(tokens[0], "echo") == 0) {
        builtin_echo(argc, tokens);
        return;
    } else if (strcmp(tokens[0], "cd") == 0) {
        builtin_cd(argc, tokens);
        return;
    }else if (strcmp(tokens[0], "clear") == 0)
{
    builtin_clear();
    return;
}
    

    // 3. External command check (after removing &t)
    if (!is_external_command(tokens[0])) {
        fprintf(stderr, "shellx: command not found: %s\n", tokens[0]);
        return;
    }

    // 4. Execution Mode
    if (is_thread_mode) {
        // Build the full command string for system()
        char full_command[256];
        if (argc == 1) {
            snprintf(full_command, sizeof(full_command), "./commands/%s", tokens[0]);
        } else if (argc == 2) {
            snprintf(full_command, sizeof(full_command), "./commands/%s %s", tokens[0], tokens[1]);
        } else if (argc == 3) {
            snprintf(full_command, sizeof(full_command), "./commands/%s %s %s", tokens[0], tokens[1], tokens[2]);
        }
        
        // Dispatch to thread mode
        run_in_thread(full_command);

    } else {
        // Normal fork + execl mode
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            return;
        }

        if (pid == 0) { // Child
            char path[128];
            snprintf(path, sizeof(path), "./commands/%s", tokens[0]);

            if (argc == 1) execl(path, tokens[0], NULL);
            else if (argc == 2) execl(path, tokens[0], tokens[1], NULL);
            else if (argc == 3) execl(path, tokens[0], tokens[1], tokens[2], NULL);
            else {
                fprintf(stderr, "Too many arguments (max 2 supported)\n");
                exit(1);
            }
            perror("execl failed");
            exit(1);
        } else { // Parent
            wait(NULL);
        }
    }
}