#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: rm <file>\n");
        return EXIT_FAILURE;
    }

    if (unlink(argv[1]) == -1)
    {
        perror("unlink");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}