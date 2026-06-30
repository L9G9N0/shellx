#include <stdio.h>
#include <unistd.h>
#include <limits.h>
#include <stdlib.h>
void builtin_pwd(int argc, char *argv[])
{
    (void)argv; // Suppress unused parameter warning
    if (argc > 1)
    {
        printf("pwd: too many arguments\n");
        return;
    }

    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof(cwd)) != NULL)
    {
        printf("%s\n", cwd);
    }
    else
    {
        perror("pwd");
    }
}

void builtin_echo(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++)
    {
        printf("%s", argv[i]);

        if (i != argc - 1)
            printf(" ");
    }

    printf("\n");
}
void builtin_clear(void)
{
    int status = system("clear");

    if (status == -1)
    {
        perror("clear");
    }
}
int builtin_cd(int argc, char *argv[])
{
    if (argc == 1)
    {
        printf("cd: missing operand\n");
        return -1;
    }

    if (argc > 2)
    {
        printf("cd: too many arguments\n");
        return -1;
    }

    int result = chdir(argv[1]);

    if (result == -1)
    {
        perror("cd");
        return -1;
    }

    return 0;
}