#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../include/builtin.h"
#include "../include/dispatcher.h"

void dispatch_command(int argc, char **tokens)
{
    if (strcmp(tokens[0], "pwd") == 0)
    {
        builtin_pwd(argc, tokens);
    }
    else if (strcmp(tokens[0], "echo") == 0)
    {
        builtin_echo(argc, tokens);
    }
    else if (strcmp(tokens[0], "cd") == 0)
    {
        builtin_cd(argc, tokens);
    }
    else
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
        }
        else if (pid == 0)
        {
            execvp(tokens[0], tokens);

            perror(tokens[0]);
            exit(EXIT_FAILURE);
        }
        else
        {
            waitpid(pid, NULL, 0);
        }
    }
}