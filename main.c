#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define TOK_DELIM " \t\r\n"
#define RED "\033[0;31m"
#define RESET "\033[0m"

char *read_line();
char **split_line(char *line);
int dash_execute(char **args);
int dash_exit(char **args);

char *read_line()
{
    int buffsize = 1024;
    int position = 0;
    char *buffer = malloc(sizeof(char) * buffsize);
    int c;

    if (!buffer)
    {
        fprintf(stderr, "%sdash: Allocation error%s\n", RED, RESET);
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        c = getchar();
        if (c == EOF || c == '\n')
        {
            buffer[position] = '\0';
            return buffer;
        }
        else
        {
            buffer[position] = c;
        }
        position++;

        if (position >= buffsize)
        {
            buffsize += 1024;
            buffer = realloc(buffer, buffsize);

            if (!buffer)
            {
                fprintf(stderr, "%sdash: Allocation error%s\n", RED, RESET);
                exit(EXIT_FAILURE);
            }
        }
    }
}

char **split_line(char *line)
{
    int buffsize = 64, position = 0;
    char **tokens = malloc(buffsize * sizeof(char *));
    char *token;

    if (!tokens)
    {
        fprintf(stderr, "%sdash: Allocation error%s\n", RED, RESET);
        exit(EXIT_FAILURE);
    }

    token = strtok(line, TOK_DELIM);
    while (token != NULL)
    {
        tokens[position] = token;
        position++;

        if (position >= buffsize)
        {
            buffsize += 64;
            tokens = realloc(tokens, buffsize * sizeof(char *));
            if (!tokens)
            {
                fprintf(stderr, "%sdash: Allocation error%s\n", RED, RESET);
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, TOK_DELIM);
    }
    tokens[position] = NULL;
    return tokens;
}

int dash_exit(char **args)
{
    return 0; // terminar loop
}

int dash_execute(char **args)
{
    pid_t pid;
    int status;

    if (args[0] == NULL)
    {
        // comando vacío
        return 1;
    }

    if (strcmp(args[0], "exit") == 0)
    {
        return dash_exit(args);
    }

    pid = fork();
    if (pid == 0)
    {
        // Proceso hijo
        if (execvp(args[0], args) == -1)
        {
            fprintf(stderr, "%sdash: command not found: %s%s\n", RED, args[0], RESET);
        }
        exit(EXIT_FAILURE);
    }
    else if (pid < 0)
    {
        // Error al crear proceso
        fprintf(stderr, "%sdash: error forking%s\n", RED, RESET);
    }
    else
    {
        // Proceso padre espera al hijo
        waitpid(pid, &status, WUNTRACED);
    }

    return 1; // continuar loop
}

void loop()
{
    char *line;
    char **args;
    int status = 1;

    do
    {
        printf("> ");
        line = read_line();
        args = split_line(line);
        status = dash_execute(args);

        free(line);
        free(args);
    } while (status);
}

int main()
{
    loop();
    return 0;
}
