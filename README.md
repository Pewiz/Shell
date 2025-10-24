# Mini-Shell en C

## 📋 Descripción General

Este proyecto implementa una mini-shell interactiva en C para sistemas Linux que permite ejecutar programas externos, gestionar procesos en primer y segundo plano, evitar procesos zombis y mostrar reportes de memoria del sistema y de cada proceso ejecutado.

---

## 🎯 Características Principales

### ✅ Funcionalidades Implementadas

1. **Comandos Internos (Built-in)**
   - `cd [directorio]` - Cambiar de directorio
   - `exit` - Salir de la shell con resumen de estadísticas
   - `help` - Mostrar ayuda de comandos disponibles

2. **Ejecución de Programas Externos**
   - Comandos simples: `ls`, `pwd`, `date`
   - Comandos con argumentos: `ls -la /tmp`
   - Ejecución múltiple simultánea: `gedit firefox chrome`
   - Procesos en segundo plano: `sleep 10 &`

3. **Gestión de Procesos**
   - Ejecución en primer plano (espera a que termine)
   - Ejecución en segundo plano (no bloquea la shell)
   - Prevención de procesos zombis
   - Soporte para múltiples hilos concurrentes

4. **Reportes de Memoria**
   - Memoria usada por cada proceso hijo
   - Memoria total del sistema
   - Memoria libre y disponible
   - Resumen final al salir

5. **Interfaz Mejorada**
   - Prompt con directorio actual: `minish:/ruta/actual>`
   - Colores para mejor visualización
   - Mensajes informativos claros

---

## 🏗️ Arquitectura del Código

### Estructura de Archivos

```
Shell/
├── main.c           # Código fuente principal
├── output/
│   └── main         # Ejecutable compilado
└── README.md        # Este archivo
```

### Bibliotecas Utilizadas

```c
#include <stdio.h>           // Entrada/salida estándar
#include <stdlib.h>          // Funciones de utilidad (malloc, free, exit)
#include <string.h>          // Manipulación de strings (strcmp, strtok)
#include <unistd.h>          // API POSIX (fork, execvp, chdir, getcwd)
#include <sys/types.h>       // Tipos de datos del sistema
#include <sys/wait.h>        // Espera de procesos (waitpid)
#include <pthread.h>         // Gestión de hilos POSIX
#include <semaphore.h>       // Semáforos para sincronización
#include <sys/resource.h>    // Información de recursos (getrusage)
#include <sys/sysinfo.h>     // Información del sistema (sysinfo)
```

### Variables Globales

```c
sem_t semaphore;              // Semáforo para controlar concurrencia de hilos
int total_procesos = 0;       // Contador de procesos ejecutados
long total_memoria_usada = 0; // Acumulador de memoria usada (KB)
```

---

## 🔧 Funciones Principales

### 1. **Lectura y Parseo de Comandos**

#### `char *leer_comando()`
- **Propósito**: Lee una línea de entrada del usuario
- **Funcionamiento**:
  - Aloca un buffer dinámico de 1024 bytes
  - Lee caracteres uno por uno con `getchar()`
  - Si se llena el buffer, lo expande con `realloc()`
  - Retorna al presionar Enter o EOF
- **Retorno**: String con el comando ingresado

#### `char **dividir_linea(char *line)`
- **Propósito**: Divide una línea en tokens (palabras)
- **Funcionamiento**:
  - Usa `strtok()` para separar por espacios, tabs y saltos de línea
  - Crea un array dinámico de strings
  - Expande el array si es necesario
  - Termina el array con `NULL`
- **Retorno**: Array de strings con cada palabra
- **Ejemplo**: `"ls -la /tmp"` → `["ls", "-la", "/tmp", NULL]`

---

### 2. **Comandos Internos**

#### `int comando_cd(char **args)`
- **Propósito**: Cambia el directorio actual
- **Funcionamiento**:
  - Verifica que se proporcione un directorio
  - Usa `chdir()` para cambiar de directorio
  - Muestra error si falla
- **Retorno**: `1` (continuar shell)

#### `void mostrar_ayuda()`
- **Propósito**: Muestra la ayuda de comandos
- **Funcionamiento**:
  - Imprime lista de comandos internos
  - Muestra ejemplos de uso
  - Usa colores para mejor legibilidad

#### `int dash_exit(char **args)`
- **Propósito**: Termina la shell
- **Funcionamiento**:
  - Llama a `mostrar_resumen_final()`
  - Retorna `0` para terminar el loop principal
- **Retorno**: `0` (terminar shell)

---

### 3. **Ejecución de Procesos**

#### `int ejecucion_simple(char **args)`
- **Propósito**: Ejecuta un solo comando (con o sin argumentos)
- **Funcionamiento**:
  1. Verifica si es comando interno (`cd`, `help`, `exit`)
  2. Si es interno, lo ejecuta directamente
  3. Si es externo:
     - Detecta si tiene `&` al final (segundo plano)
     - Llama a `fork()` para crear proceso hijo
     - En el hijo: ejecuta `execvp(args[0], args)`
     - En el padre:
       - Si es primer plano: espera con `waitpid()`
       - Si es segundo plano: continúa sin esperar
  4. Muestra reporte de memoria
- **Retorno**: `1` (continuar shell) o `0` (salir)

#### `void *ejecucion_compleja(void *arg)`
- **Propósito**: Ejecuta un comando en un hilo separado
- **Funcionamiento**:
  1. Recibe el nombre del comando como argumento
  2. `sem_wait()` - Espera permiso del semáforo
  3. Crea proceso hijo con `fork()`
  4. Ejecuta el comando con `execvp()`
  5. Espera a que termine con `waitpid()`
  6. Muestra reporte de memoria
  7. `sem_post()` - Libera el semáforo
- **Uso**: Para ejecutar múltiples comandos simultáneamente

---

### 4. **Gestión de Memoria**

#### `void mostrar_memoria_sistema()`
- **Propósito**: Muestra información de memoria del sistema
- **Funcionamiento**:
  - Usa `sysinfo()` para obtener información del sistema
  - Muestra: memoria total, libre y disponible
  - Convierte bytes a MB para mejor legibilidad

#### `void mostrar_uso_memoria_proceso(pid_t pid)`
- **Propósito**: Muestra memoria usada por un proceso específico
- **Funcionamiento**:
  - Usa `getrusage(RUSAGE_CHILDREN, &uso)` para obtener uso de recursos
  - Obtiene `ru_maxrss` (memoria máxima residente en KB)
  - Acumula en `total_memoria_usada`
  - Muestra el resultado

#### `void mostrar_resumen_final()`
- **Propósito**: Muestra resumen al salir de la shell
- **Funcionamiento**:
  - Muestra total de procesos ejecutados
  - Muestra memoria total usada por todos los procesos
  - Muestra estado final de memoria del sistema

---

### 5. **Loop Principal**

#### `void loop()`
- **Propósito**: Loop principal de la shell
- **Funcionamiento**:

1. **Muestra mensaje de bienvenida**

2. **Loop infinito hasta que status = 0**:
   
   a. **Muestra prompt con directorio actual**
   ```c
   getcwd(cwd, sizeof(cwd))  // Obtiene directorio actual
   printf("minish:%s> ", cwd)
   ```

   b. **Lee y procesa comando**
   ```c
   line = leer_comando()      // Lee entrada del usuario
   args = dividir_linea(line) // Divide en tokens
   ```

   c. **Cuenta argumentos**
   ```c
   while (args[count] != NULL) count++;
   ```

   d. **Decide tipo de ejecución**:
   
   - **¿Es comando interno?** → `ejecucion_simple()`
   - **¿Tiene argumentos con `-` o `/`?** → `ejecucion_simple()`
   - **¿Son múltiples comandos sin argumentos?** → **Ejecución concurrente**:
     ```c
     // Crear hilos para cada comando
     pthread_t *threads = malloc(count * sizeof(pthread_t));
     
     for (i = 0; i < count; i++)
         pthread_create(&threads[i], NULL, ejecucion_compleja, args[i]);
     
     // Esperar a que todos terminen
     for (i = 0; i < count; i++)
         pthread_join(threads[i], NULL);
     ```

   e. **Limpia memoria y zombis**
   ```c
   free(line);
   free(args);
   while (waitpid(-1, NULL, WNOHANG) > 0);  // Limpia zombis
   ```

---

## 🔄 Flujo de Ejecución Completo

### Caso 1: Comando Simple (`ls -l`)

```
┌─────────────────────────────────────────────────────────┐
│ 1. Usuario escribe: ls -l                              │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 2. leer_comando() lee "ls -l"                          │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 3. dividir_linea() → ["ls", "-l", NULL]               │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 4. Cuenta argumentos: count = 2                        │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 5. Detecta "-l" → tiene_argumentos = 1                │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 6. Llama ejecucion_simple(["ls", "-l", NULL])         │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 7. fork() → crea proceso hijo                          │
│    ┌──────────────────┬──────────────────┐             │
│    │   PADRE (shell)  │   HIJO (ls)      │             │
│    │                  │                  │             │
│    │ waitpid()        │ execvp("ls",     │             │
│    │ (espera...)      │        ["-l"])   │             │
│    │                  │ → ejecuta ls     │             │
│    │                  │ → muestra archiv.│             │
│    │                  │ → exit()         │             │
│    │ (despierta)      │                  │             │
│    └──────────────────┴──────────────────┘             │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 8. mostrar_uso_memoria_proceso(pid)                    │
│    → [Proceso 1234] Memoria: 128 KB                    │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 9. mostrar_memoria_sistema()                           │
│    → [Memoria Sistema] Total: 8GB | Libre: 2GB        │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 10. Vuelve a mostrar prompt                            │
│     minish:/ruta/actual>                               │
└─────────────────────────────────────────────────────────┘
```

---

### Caso 2: Múltiples Comandos Simultáneos (`gedit firefox`)

```
┌─────────────────────────────────────────────────────────┐
│ 1. Usuario escribe: gedit firefox                      │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 2. leer_comando() lee "gedit firefox"                  │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 3. dividir_linea() → ["gedit", "firefox", NULL]       │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 4. Cuenta argumentos: count = 2                        │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 5. NO es comando interno                               │
│    NO tiene argumentos con "-" o "/"                   │
│    → Modo MÚLTIPLE                                     │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 6. Crea 2 hilos                                        │
│    pthread_t threads[2]                                │
└─────────────────┬───────────────────────────────────────┘
                  │
        ┌─────────┴─────────┐
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│  HILO 1       │   │  HILO 2       │
│  gedit        │   │  firefox      │
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ sem_wait()    │   │ sem_wait()    │
│ (espera turno)│   │ (espera turno)│
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ fork()        │   │ fork()        │
│ → hijo gedit  │   │ → hijo firefox│
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ execvp(gedit) │   │execvp(firefox)│
│ → abre gedit  │   │→ abre firefox │
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ waitpid()     │   │ waitpid()     │
│ (espera fin)  │   │ (espera fin)  │
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ Muestra       │   │ Muestra       │
│ memoria       │   │ memoria       │
└───────┬───────┘   └───────┬───────┘
        │                   │
        ▼                   ▼
┌───────────────┐   ┌───────────────┐
│ sem_post()    │   │ sem_post()    │
│ (libera)      │   │ (libera)      │
└───────┬───────┘   └───────┬───────┘
        │                   │
        └─────────┬─────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 7. pthread_join() espera a que ambos hilos terminen    │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 8. Libera memoria de hilos                             │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 9. Vuelve a mostrar prompt                             │
│    minish:/ruta/actual>                                │
└─────────────────────────────────────────────────────────┘
```

---

### Caso 3: Comando en Segundo Plano (`sleep 10 &`)

```
┌─────────────────────────────────────────────────────────┐
│ 1. Usuario escribe: sleep 10 &                         │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 2. dividir_linea() → ["sleep", "10", "&", NULL]       │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 3. ejecucion_simple() detecta "&" al final             │
│    es_segundo_plano(args, &count)                      │
│    → Elimina "&" del array                             │
│    → segundo_plano = 1                                 │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 4. fork() → crea proceso hijo                          │
│    ┌──────────────────┬──────────────────┐             │
│    │   PADRE (shell)  │   HIJO (sleep)   │             │
│    │                  │                  │             │
│    │ NO espera        │ execvp("sleep",  │             │
│    │ (segundo plano)  │        ["10"])   │             │
│    │                  │ → duerme 10 seg  │             │
│    │ Muestra PID      │ ...              │             │
│    │ [Proceso bg] PID │ ...              │             │
│    │                  │ → exit()         │             │
│    │ Continúa...      │                  │             │
│    └──────────────────┴──────────────────┘             │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 5. Shell muestra prompt inmediatamente                 │
│    minish:/ruta/actual>                                │
│    (usuario puede seguir trabajando)                   │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 6. En cada iteración del loop:                         │
│    while (waitpid(-1, NULL, WNOHANG) > 0);            │
│    → Limpia procesos zombis que terminaron             │
└─────────────────────────────────────────────────────────┘
```

---

### Caso 4: Comando Interno (`cd /tmp`)

```
┌─────────────────────────────────────────────────────────┐
│ 1. Usuario escribe: cd /tmp                            │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 2. dividir_linea() → ["cd", "/tmp", NULL]             │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 3. Detecta que es comando interno (cd)                 │
│    → es_comando_interno = 1                            │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 4. ejecucion_simple() → if (strcmp("cd") == 0)         │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 5. comando_cd(["cd", "/tmp", NULL])                    │
│    → chdir("/tmp")                                     │
│    → Cambia directorio actual del proceso shell        │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 6. Vuelve al loop                                      │
│    getcwd() obtiene nuevo directorio                   │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 7. Muestra nuevo prompt                                │
│    minish:/tmp>                                        │
└─────────────────────────────────────────────────────────┘
```

---

### Caso 5: Salir de la Shell (`exit`)

```
┌─────────────────────────────────────────────────────────┐
│ 1. Usuario escribe: exit                               │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 2. ejecucion_simple() → if (strcmp("exit") == 0)       │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 3. dash_exit()                                         │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 4. mostrar_resumen_final()                             │
│    ┌───────────────────────────────────────────┐       │
│    │ === Resumen de Ejecución ===              │       │
│    │ Total de procesos: 15                     │       │
│    │ Memoria total usada: 5280 KB              │       │
│    │ [Memoria Sistema] Total: 8GB | Libre: 2GB│       │
│    │ ¡Hasta luego!                             │       │
│    └───────────────────────────────────────────┘       │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 5. Retorna 0 → status = 0                              │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 6. loop() termina (do-while condition = 0)             │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 7. main() → sem_destroy(&semaphore)                    │
└─────────────────┬───────────────────────────────────────┘
                  │
                  ▼
┌─────────────────────────────────────────────────────────┐
│ 8. return 0 → Programa termina                         │
└─────────────────────────────────────────────────────────┘
```

---

## 🛠️ Compilación y Ejecución

### Compilar

```bash
gcc -Wall -Wextra -g3 main.c -o output/main -pthread
```

**Flags utilizados:**
- `-Wall` - Activa todas las advertencias
- `-Wextra` - Advertencias adicionales
- `-g3` - Información de depuración (nivel máximo)
- `-pthread` - Enlaza biblioteca de hilos POSIX
- `-o output/main` - Especifica archivo de salida

### Ejecutar

```bash
cd output
./main
```

O directamente:

```bash
./output/main
```

---

## 📖 Ejemplos de Uso

### Ejemplo 1: Comandos Básicos

```bash
minish:/home/user> pwd
/home/user
[Proceso 1234] Memoria máxima usada: 64 KB
[Memoria Sistema] Total: 8192 MB | Libre: 2048 MB | Disponible: 2560 MB

minish:/home/user> ls -la
total 48
drwxr-xr-x  6 user user 4096 oct 24 10:30 .
drwxr-xr-x 24 root root 4096 oct 20 08:15 ..
-rw-r--r--  1 user user  220 oct 15 12:00 .bash_logout
...
[Proceso 1235] Memoria máxima usada: 128 KB
[Memoria Sistema] Total: 8192 MB | Libre: 2046 MB | Disponible: 2558 MB

minish:/home/user> date
jue 24 oct 2025 10:32:15 -03
[Proceso 1236] Memoria máxima usada: 96 KB
[Memoria Sistema] Total: 8192 MB | Libre: 2045 MB | Disponible: 2557 MB
```

### Ejemplo 2: Cambiar Directorio

```bash
minish:/home/user> cd Documents
minish:/home/user/Documents> pwd
/home/user/Documents

minish:/home/user/Documents> cd /tmp
minish:/tmp> ls
file1.txt  file2.txt  tempdir/

minish:/tmp> cd ..
minish:/> cd ~
minish:/home/user>
```

### Ejemplo 3: Múltiples Comandos Simultáneos

```bash
minish:/home/user> gedit firefox
[Ejecutando 2 comandos simultáneamente]
[Proceso 1240] Memoria máxima usada: 15360 KB
[Memoria Sistema] Total: 8192 MB | Libre: 1980 MB | Disponible: 2490 MB
[Proceso 1241] Memoria máxima usada: 25600 KB
[Memoria Sistema] Total: 8192 MB | Libre: 1955 MB | Disponible: 2465 MB

minish:/home/user> xterm htop gnome-calculator
[Ejecutando 3 comandos simultáneamente]
...
```

### Ejemplo 4: Segundo Plano

```bash
minish:/home/user> sleep 30 &
[Proceso en segundo plano] PID: 1250

minish:/home/user> # La shell sigue disponible inmediatamente
minish:/home/user> ps
  PID TTY          TIME CMD
 1200 pts/0    00:00:00 bash
 1248 pts/0    00:00:00 main
 1250 pts/0    00:00:00 sleep
 1251 pts/0    00:00:00 ps

minish:/home/user> # Después de 30 segundos, el proceso termina automáticamente
```

### Ejemplo 5: Salir con Resumen

```bash
minish:/home/user> exit

=== Resumen de Ejecución ===
Total de procesos ejecutados: 12
Memoria total usada por procesos hijos: 45824 KB
[Memoria Sistema] Total: 8192 MB | Libre: 2100 MB | Disponible: 2610 MB

¡Hasta luego!

user@hostname:~$
```

---

## 🧵 Conceptos Técnicos Utilizados

### 1. **Procesos (fork/exec)**

```c
pid_t pid = fork();  // Crea una copia del proceso actual

if (pid == 0) {
    // HIJO: código que ejecuta el proceso hijo
    execvp(comando, args);  // Reemplaza el proceso con el nuevo programa
    exit(1);  // Solo se ejecuta si execvp falla
}
else if (pid > 0) {
    // PADRE: código que ejecuta el proceso padre
    waitpid(pid, &status, 0);  // Espera a que el hijo termine
}
else {
    // ERROR: fork() falló
}
```

**¿Por qué fork() + execvp()?**
- `fork()` crea un proceso hijo idéntico al padre
- `execvp()` reemplaza el proceso hijo con el nuevo programa
- El padre puede esperar al hijo o continuar (segundo plano)

### 2. **Hilos (pthreads)**

```c
pthread_t thread;
pthread_create(&thread, NULL, funcion, argumento);  // Crea hilo
pthread_join(thread, NULL);  // Espera a que el hilo termine
```

**¿Por qué hilos para múltiples comandos?**
- Permiten ejecutar múltiples comandos verdaderamente en paralelo
- Cada hilo crea su propio proceso hijo
- Más eficiente que crear múltiples procesos desde el padre

### 3. **Semáforos**

```c
sem_t semaphore;
sem_init(&semaphore, 0, 100);  // Inicializa con 100 permisos

sem_wait(&semaphore);  // Decrementa (espera si es 0)
// ... sección crítica ...
sem_post(&semaphore);  // Incrementa (libera)

sem_destroy(&semaphore);  // Destruye al terminar
```

**¿Para qué el semáforo?**
- Limita cuántos hilos pueden ejecutarse simultáneamente
- Previene sobrecarga del sistema
- En este caso: máximo 100 hilos concurrentes

### 4. **Prevención de Zombis**

Un proceso zombi es un proceso que terminó pero cuyo padre no ha leído su código de salida.

**Prevención implementada:**

```c
// En primer plano:
waitpid(pid, &status, 0);  // Espera y limpia el proceso hijo

// En segundo plano:
while (waitpid(-1, NULL, WNOHANG) > 0);  // Limpia zombis sin bloquear
```

**`WNOHANG`**: No bloquea si no hay hijos que limpiar

### 5. **Gestión de Memoria Dinámica**

```c
char *buffer = malloc(size);  // Aloca memoria
buffer = realloc(buffer, new_size);  // Redimensiona
free(buffer);  // Libera memoria
```

**Importante**: Siempre liberar la memoria alocada para evitar memory leaks.

---

## 🎨 Código de Colores

La shell usa códigos ANSI para mejorar la experiencia visual:

```c
#define RED     "\033[0;31m"  // Errores
#define GREEN   "\033[0;32m"  // Éxito / comandos
#define YELLOW  "\033[0;33m"  // Títulos
#define BLUE    "\033[0;34m"  // Información del sistema
#define RESET   "\033[0m"     // Resetear color
```

**Uso:**
```c
printf("%sError%s\n", RED, RESET);  // Imprime "Error" en rojo
```

---

## ⚠️ Limitaciones Conocidas

1. **No soporta pipes (`|`)**: No se pueden encadenar comandos como `ls | grep txt`

2. **No soporta redirecciones (`>`, `<`)**: No se puede redirigir entrada/salida

3. **No soporta variables de entorno**: No se pueden usar variables como `$HOME`

4. **No soporta expansión de wildcards**: `*.txt` no se expande automáticamente

5. **Memoria de procesos en segundo plano**: No se reporta cuando terminan

6. **Comandos complejos**: No soporta scripts o comandos compuestos

---

## 🔒 Seguridad

- ✅ **Validación de argumentos**: Verifica punteros NULL antes de usar
- ✅ **Control de errores**: Maneja errores de fork(), exec(), malloc()
- ✅ **Sin buffer overflows**: Usa realloc() cuando el buffer se llena
- ✅ **Liberación de recursos**: Libera memoria y destruye semáforo al salir

---

## 📚 Referencias

- **POSIX API**: fork(), execvp(), waitpid(), chdir(), getcwd()
- **Pthreads**: pthread_create(), pthread_join()
- **Semáforos**: sem_init(), sem_wait(), sem_post(), sem_destroy()
- **Gestión de memoria**: malloc(), realloc(), free()
- **Información del sistema**: sysinfo(), getrusage()

---

## 👨‍💻 Autor

Proyecto desarrollado para el curso de Sistemas Operativos

---

## 📄 Licencia

Este proyecto es de código abierto y está disponible para fines educativos.

---

## 🐛 Reporte de Bugs

Si encuentras algún bug o tienes sugerencias de mejora, por favor documenta:
1. El comando que ejecutaste
2. El comportamiento esperado
3. El comportamiento observado
4. Mensaje de error (si aplica)

---

**¡Disfruta tu mini-shell!** 🚀
