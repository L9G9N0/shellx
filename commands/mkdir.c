#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: mkdir <directory>\n");
        return EXIT_FAILURE;
    }

    if (mkdir(argv[1], 0755) == -1)
    {
        perror("mkdir");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}