#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/shell.h"
#include "../include/parser.h"
#include "../include/dispatcher.h"

void start_shell(void)
{
    char *line = NULL;
    size_t linecap = 0;

    while (1)
    {
        printf("shellx> ");
        fflush(stdout);

        ssize_t bytes = getline(&line, &linecap, stdin);

        if (bytes == -1)
        {
            printf("\nBye!\n");
            break;
        }

        char **tokens = tokenize(line);

        if (tokens == NULL || tokens[0] == NULL)
        {
            free_tokens(tokens);
            continue;
        }

        int argc = 0;

        while (tokens[argc] != NULL)
        {
            argc++;
        }

        if (strcmp(tokens[0], "exit") == 0)
        {
            printf("Universe Destroyed :)\n");

            free_tokens(tokens);
            break;
        }

        dispatch_command(argc, tokens);

        free_tokens(tokens);
    }

    free(line);
}