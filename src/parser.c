#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/parser.h"

#define MAX_TOKENS 64

char **tokenize(char *line)
{
    char **tokens = malloc(sizeof(char *) * MAX_TOKENS);

    if (tokens == NULL)
    {
        perror("malloc");
        return NULL;
    }

    int index = 0;
    char *saveptr = NULL;

    char *token = strtok_r(line, " \t\n", &saveptr);

    while (token != NULL && index < MAX_TOKENS - 1)
    {
        tokens[index] = token;
        index++;

        token = strtok_r(NULL, " \t\n", &saveptr);
    }

    tokens[index] = NULL;

    return tokens;
}

void free_tokens(char **tokens)
{
    if (tokens == NULL)
        return;

    free(tokens);
}