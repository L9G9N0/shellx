#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    time_t current_time = time(NULL);

    if (current_time == (time_t)-1)
    {
        perror("time");
        return EXIT_FAILURE;
    }

    struct tm *local = localtime(&current_time);

    if (local == NULL)
    {
        perror("localtime");
        return EXIT_FAILURE;
    }

    char buffer[100];

    if (strftime(buffer, sizeof(buffer), "%c", local) == 0)
    {
        fprintf(stderr, "strftime failed\n");
        return EXIT_FAILURE;
    }

    printf("%s\n", buffer);

    return EXIT_SUCCESS;
}