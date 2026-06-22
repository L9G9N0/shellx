#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/shell.h"
#include "../include/parser.h"

void start_shell(void)
{
    while (1)
    {
        printf("shellx> ");
        fflush(stdout);

        char *line = NULL;
        size_t linecap = 0;

        ssize_t bytes = getline(&line, &linecap, stdin);

        if (bytes == -1)
        {
            printf("\nBye!\n");
            free(line);
            break;
        }

        if (strcmp(line, "exit\n") == 0)
        {
            printf("Universe Destroyed :)\n");
            free(line);
            break;
        }

        char **tokens = tokenize(line);

        if (tokens != NULL)
        {
            for (int i = 0; tokens[i] != NULL; i++)
            {
                printf("Token[%d] = %s\n", i, tokens[i]);
            }

            free_tokens(tokens);
        }

        free(line);
    }
}