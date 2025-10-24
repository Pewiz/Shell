#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>

#define TOK_DELIM " \t\r\n"
#define RED "\033[0;31m"
#define RESET "\033[0m"
#define GREEN "\033[0;32m"
#define YELLOW "\033[0;33m"
#define BLUE "\033[0;34m"

sem_t semaphore;
int total_procesos = 0;
long total_memoria_usada = 0;

char *leer_comando();
char **dividir_linea(char *line);
void *ejecucion_compleja(void *arg);
int ejecucion_simple(char **args);
void mostrar_memoria_sistema();
void mostrar_uso_memoria_proceso(pid_t pid);
void mostrar_ayuda();
int comando_cd(char **args);
int es_segundo_plano(char **args, int *count);
void mostrar_resumen_final();

char *leer_comando()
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

char **dividir_linea(char *line)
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
    mostrar_resumen_final();
    return 0;
}

void mostrar_memoria_sistema()
{
    struct sysinfo info;
    if (sysinfo(&info) == 0)
    {
        printf("%s[Memoria Sistema]%s Total: %ld MB | Libre: %ld MB | Disponible: %ld MB\n",
               BLUE, RESET,
               info.totalram / (1024 * 1024),
               info.freeram / (1024 * 1024),
               (info.freeram + info.bufferram) / (1024 * 1024));
    }
}

void mostrar_uso_memoria_proceso(pid_t pid)
{
    struct rusage uso;
    if (getrusage(RUSAGE_CHILDREN, &uso) == 0)
    {
        long mem_kb = uso.ru_maxrss;
        total_memoria_usada += mem_kb;
        printf("%s[Proceso %d]%s Memoria máxima usada: %ld KB\n",
               GREEN, pid, RESET, mem_kb);
    }
}

void mostrar_ayuda()
{
    printf("\n%s-HELP-%s\n", YELLOW, RESET);
    printf("Comandos:\n");
    printf("  %scd [directorio]%s  - Cambiar de directorio\n", GREEN, RESET);
    printf("  %sexit%s             - Salir de la shell\n", GREEN, RESET);
    printf("  %shelp%s             - Mostrar esta ayuda\n", GREEN, RESET);
}

int comando_cd(char **args)
{
    if (args[1] == NULL)
    {
        fprintf(stderr, "%scd: falta el argumento (directorio)%s\n", RED, RESET);
    }
    else
    {
        if (chdir(args[1]) != 0)
        {
            perror("cd");
        }
    }
    return 1;
}

int es_segundo_plano(char **args, int *count)
{
    if (*count > 0 && strcmp(args[*count - 1], "&") == 0)
    {
        args[*count - 1] = NULL;
        (*count)--;
        return 1;
    }
    return 0;
}

void mostrar_resumen_final()
{
    printf("\n%s-Resumen-%s\n", YELLOW, RESET);
    printf("Total de procesos: %s%d%s\n", GREEN, total_procesos, RESET);
    printf("Memoria total usada del hijo: %s%ld KB%s\n", GREEN, total_memoria_usada, RESET);
    mostrar_memoria_sistema();
}


void *ejecucion_compleja(void *arg)
{
    char *comando = (char *)arg;
    pid_t pid;
    int status;
    
    sem_wait(&semaphore);
    
    pid = fork();
    if (pid == 0)
    {
        char *args[2];
        args[0] = comando;
        args[1] = NULL;
        
        if (execvp(args[0], args) == -1)
        {
            fprintf(stderr, "%sError: Comando no encontrado: %s%s\n", RED, args[0], RESET);
        }
        exit(EXIT_FAILURE);
    }
    else if (pid < 0)
    {
        fprintf(stderr, "%sError: Creacion de hijo%s\n", RED, RESET);
    }
    else
    {
        // Esperar al hijo para evitar zombis
        waitpid(pid, &status, 0);
        total_procesos++;
        mostrar_uso_memoria_proceso(pid);
        mostrar_memoria_sistema();
    }
    
    sem_post(&semaphore);
    
    return NULL;
}

int ejecucion_simple(char **args)
{
    pid_t pid;
    int status;
    int segundo_plano = 0;

    if (args[0] == NULL)
    {
        return 1;
    }

    if (strcmp(args[0], "exit") == 0)
    {
        return dash_exit(args);
    }
    
    if (strcmp(args[0], "help") == 0)
    {
        mostrar_ayuda();
        return 1;
    }
    
    if (strcmp(args[0], "cd") == 0)
    {
        return comando_cd(args);
    }

    // Verificar si es segundo plano
    int count = 0;
    while (args[count] != NULL) count++;
    segundo_plano = es_segundo_plano(args, &count);

    pid = fork();
    if (pid == 0)
    {
        if (execvp(args[0], args) == -1)
        {
            fprintf(stderr, "%sError: Comando no encontrado: %s%s\n", RED, args[0], RESET);
        }
        exit(EXIT_FAILURE);
    }
    else if (pid < 0)
    {
        fprintf(stderr, "%sError: Creacion de hijo%s\n", RED, RESET);
    }
    else
    {
        if (segundo_plano)
        {
            printf("%s[Proceso en segundo plano] PID: %d%s\n", BLUE, pid, RESET);
            total_procesos++;
        }
        else
        {
            // Primer plano: esperar al hijo
            waitpid(pid, &status, WUNTRACED);
            total_procesos++;
            mostrar_uso_memoria_proceso(pid);
            mostrar_memoria_sistema();
        }
    }

    return 1;
}

void loop()
{
    char *line;
    char **args;
    int status = 1;
    char cwd[1024];

    printf("\n%s-Mini Shell-%s\n", YELLOW, RESET);
    printf("Escribe '%shelp%s' para ver los comandos disponibles\n\n", GREEN, RESET);

    do
    {
        // Directorio actual
        if (getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf("%sminish%s:%s%s%s> ", GREEN, RESET, BLUE, cwd, RESET);
        }
        else
        {
            printf("minish> ");
        }
        line = leer_comando();
        args = dividir_linea(line);
        
        // Contar comandos
        int count = 0;
        while (args[count] != NULL)
        {
            count++;
        }
        
        int es_comando_interno = 0;
        if (count > 0)
        {
            if (strcmp(args[0], "exit") == 0 || 
                strcmp(args[0], "help") == 0 || 
                strcmp(args[0], "cd") == 0)
            {
                es_comando_interno = 1;
            }
        }
        
        int tiene_argumentos = 0;
        if (count > 1)
        {
            for (int i = 1; i < count; i++)
            {
                if (args[i][0] == '-' || args[i][0] == '/' || args[i][0] == '&')
                {
                    tiene_argumentos = 1;
                    break;
                }
            }
        }

        if (count > 1 && !es_comando_interno && !tiene_argumentos)
        {
            pthread_t *threads = malloc(count * sizeof(pthread_t));
            
            printf("%s[Ejecutando %d comandos simultaneamente]%s\n", BLUE, count, RESET);
            
            for (int i = 0; i < count; i++)
            {
                pthread_create(&threads[i], NULL, ejecucion_compleja, (void *)args[i]);
            }
            
            for (int i = 0; i < count; i++)
            {
                pthread_join(threads[i], NULL);
            }
            
            free(threads);
        }
        else
        {
            status = ejecucion_simple(args);
        }

        free(line);
        free(args);
        
        // Limpiar procesos zombis en segundo plano
        while (waitpid(-1, NULL, WNOHANG) > 0);
        
    } while (status);
}

int main()
{
    sem_init(&semaphore, 0, 100);
    loop();
    sem_destroy(&semaphore);
    return 0;
}
