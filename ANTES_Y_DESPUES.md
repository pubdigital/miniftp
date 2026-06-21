# ANTES Y DESPUÉS - Ejemplos de Cambios

## iterative/main.c

### ANTES (línea 13)
```c
#include <syslog.h> // for syslog instead print
```

### DESPUÉS (línea 13)
```c
#include <syslog.h>
```

### ANTES (línea 15-18)
```c
int main(int argc, char **argv) {
  struct arguments args;

  if (parse_arguments(argc, argv, &args) != 0)
    return EXIT_FAILURE;

  printf("Starting server on %s:%d\n", args.address, args.port);
```

### DESPUÉS (línea 15-25)
```c
int main(int argc, char **argv) {
  struct arguments args;

  openlog("miniftp", LOG_PID | LOG_NDELAY, LOG_DAEMON);

  if (parse_arguments(argc, argv, &args) != 0) {
    closelog();
    return EXIT_FAILURE;
  }

  syslog(LOG_INFO, "Starting server on %s:%d", args.address, args.port);
```

---

## iterative/server.c

### ANTES (línea 21-24)
```c
  int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    fprintf(stderr, "Error creating socket: ");
    perror(NULL);
    return -1;
```

### DESPUÉS (línea 21-24)
```c
  int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    syslog(LOG_ERR, "Error creating socket: %m");
    return -1;
```

### ANTES (línea 74-75)
```c
  char ip_buf[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &server_addr.sin_addr, ip_buf, sizeof(ip_buf));
  printf("Listening on %s:%d\n", ip_buf, port);
```

### DESPUÉS (línea 74-76)
```c
  char ip_buf[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &server_addr.sin_addr, ip_buf, sizeof(ip_buf));
  syslog(LOG_INFO, "Listening on %s:%d", ip_buf, port);
```

---

## iterative/signals.c

### ANTES (línea 20-27)
```c
  if (in_handler) {
    fprintf(stderr, "SIGINT handler reentered!\n");
    return;
  }
  in_handler = 1;

  static int sigint_count = 0;
  fprintf(stderr, "SIGINT handler called (count = %d) in PID %d\n", ++sigint_count, getpid());

  printf("[+] SIGINT received. Shutting down...\n");
  fflush(stdout);
```

### DESPUÉS (línea 20-26)
```c
  if (in_handler) {
    syslog(LOG_CRIT, "SIGINT handler reentered!");
    return;
  }
  in_handler = 1;

  static int sigint_count = 0;
  syslog(LOG_NOTICE, "SIGINT handler called (count = %d) in PID %d", ++sigint_count, getpid());

  syslog(LOG_NOTICE, "SIGINT received. Shutting down...");
```

### ANTES (línea 44-46)
```c
  sigemptyset(&blockset);
  sigaddset(&blockset, SIGINT);
  if (sigprocmask(SIG_BLOCK, &blockset, &oldset) < 0) {
    perror("sigprocmask");
  }
```

### DESPUÉS (línea 44-47)
```c
  sigemptyset(&blockset);
  sigaddset(&blockset, SIGINT);
  if (sigprocmask(SIG_BLOCK, &blockset, &oldset) < 0) {
    syslog(LOG_ERR, "sigprocmask error: %m");
  }
```

### ANTES (línea 80-81)
```c
void setup_signals(void) {
  struct sigaction sa;

  printf("[DEBUG] Setting up signal handlers in PID %d\n", getpid());
```

### DESPUÉS (línea 81-83)
```c
void setup_signals(void) {
  struct sigaction sa;

  syslog(LOG_DEBUG, "Setting up signal handlers in PID %d", getpid());
```

---

## iterative/utils.c

### ANTES (línea 11-15)
```c
void close_fd(int fd, const char *label) {

  if (close(fd) < 0) {
    fprintf(stderr, "Error closing %s: ", label);
    perror(NULL);
  }
}
```

### DESPUÉS (línea 11-15)
```c
void close_fd(int fd, const char *label) {

  if (close(fd) < 0) {
    syslog(LOG_ERR, "Error closing %s: %m", label);
  }
}
```

### ANTES (línea 22-26)
```c
ssize_t safe_dprintf(int fd, const char *format, ...) {
  va_list args;
  va_start(args, format);
  ssize_t ret = vdprintf(fd, format, args);
  va_end(args);

  if (ret < 0) {
    perror("dprintf error: ");
  }
  return ret;
}
```

### DESPUÉS (línea 22-30)
```c
ssize_t safe_dprintf(int fd, const char *format, ...) {
  va_list args;
  va_start(args, format);
  ssize_t ret = vdprintf(fd, format, args);
  va_end(args);

  if (ret < 0) {
    syslog(LOG_ERR, "dprintf error: %m");
  }
  return ret;
}
```

---

## iterative/arguments.c

### ANTES (línea 33-36)
```c
  if (getifaddrs(&ifaddr) == -1) {
    perror("getifaddrs");
    return 0;
  }
```

### DESPUÉS (línea 33-36)
```c
  if (getifaddrs(&ifaddr) == -1) {
    syslog(LOG_ERR, "getifaddrs failed: %m");
    return 0;
  }
```

---

## iterative/pi.c

### ANTES (línea 28-32)
```c
int welcome(ftp_session_t *sess) {

  // Send initial FTP welcome message
  if (safe_dprintf(sess->control_sock, MSG_220) != sizeof(MSG_220) - 1) {
    fprintf(stderr, "Send error\n");
    close_fd(sess->control_sock, "cliente socket");
    return -1;
  }
```

### DESPUÉS (línea 28-33)
```c
int welcome(ftp_session_t *sess) {

  // Send initial FTP welcome message
  if (safe_dprintf(sess->control_sock, MSG_220) != sizeof(MSG_220) - 1) {
    syslog(LOG_ERR, "Welcome message send error");
    close_fd(sess->control_sock, "cliente socket");
    return -1;
  }
```

### ANTES (línea 44-48)
```c
  // Receive string from CC
  ssize_t len = recv(sess->control_sock, buffer, sizeof(buffer) - 1, 0);
  if (len < 0) {
    perror("Receive fail: ");
    close_fd(sess->control_sock, "cliente socket");
    return -1;
  }
```

### DESPUÉS (línea 44-49)
```c
  // Receive string from CC
  ssize_t len = recv(sess->control_sock, buffer, sizeof(buffer) - 1, 0);
  if (len < 0) {
    syslog(LOG_ERR, "Receive failed: %m");
    close_fd(sess->control_sock, "cliente socket");
    return -1;
  }
```

---

## iterative/dtp.c

### ANTES (línea 14-17)
```c
  // check if it is present in any ftpusers line
  file = fopen(path, "r");
  if (file == NULL) {
    fprintf(stderr, "Error: no se pudo abrir el archivo de usuarios.\n");
    return -1;
  }
```

### DESPUÉS (línea 14-18)
```c
  // check if it is present in any ftpusers line
  file = fopen(path, "r");
  if (file == NULL) {
    syslog(LOG_ERR, "Failed to open credentials file: %s", path);
    return -1;
  }
```

---

## concurrent/main.c

### ANTES (línea 12)
```c
#include <signal.h>
```

### DESPUÉS (línea 12-13)
```c
#include <signal.h>
#include <syslog.h>
```

### ANTES (línea 15-20)
```c
int main(int argc, char **argv) {
  struct arguments args;

  if (parse_arguments(argc, argv, &args) != 0)
    return EXIT_FAILURE;

  printf("Starting server on %s:%d\n", args.address, args.port);
```

### DESPUÉS (línea 15-25)
```c
int main(int argc, char **argv) {
  struct arguments args;

  openlog("miniftp", LOG_PID | LOG_NDELAY, LOG_DAEMON);

  if (parse_arguments(argc, argv, &args) != 0) {
    closelog();
    return EXIT_FAILURE;
  }

  syslog(LOG_INFO, "Starting server on %s:%d", args.address, args.port);
```

### ANTES (línea 39-42)
```c
    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      close_fd(new_socket, "client (fork failed)");
      continue;
    }
```

### DESPUÉS (línea 39-44)
```c
    pid_t pid = fork();
    if (pid < 0) {
      syslog(LOG_ERR, "fork failed: %m");
      close_fd(new_socket, "client (fork failed)");
      continue;
    }
```

### ANTES (línea 50-55)
```c
      // Join parent's PGID
      pid_t pgid = getpgrp();  // parent's PGID
      if (setpgid(0, pgid) < 0) {
        perror("setpgid child");
      }
      printf("Child PID %d PGID %d\n", getpid(), getpgrp());

      setup_child_signals();
```

### DESPUÉS (línea 50-56)
```c
      // Join parent's PGID
      pid_t pgid = getpgrp();  // parent's PGID
      if (setpgid(0, pgid) < 0) {
        syslog(LOG_WARNING, "setpgid child failed: %m");
      }
      syslog(LOG_DEBUG, "Child PID %d PGID %d", getpid(), getpgrp());

      setup_child_signals();
```

---

## concurrent/signals.c

### ANTES (línea 8)
```c
#include <sys/wait.h>   // for pid_t
```

### DESPUÉS (línea 8-9)
```c
#include <sys/wait.h>   // for pid_t
#include <syslog.h>
```

### ANTES (línea 118-125)
```c
void setup_signals(void) {
  struct sigaction sa;

    // Set parent as group leader
  if (setpgid(0, 0) < 0) {
    perror("setpgid parent");
    exit(EXIT_FAILURE);
  }

  printf("[DEBUG] Setting up signal handlers for parent in PID %d with PGID %d\n", getpid(), getpgrp());
```

### DESPUÉS (línea 118-127)
```c
void setup_signals(void) {
  struct sigaction sa;

    // Set parent as group leader
  if (setpgid(0, 0) < 0) {
    syslog(LOG_CRIT, "setpgid parent failed: %m");
    exit(EXIT_FAILURE);
  }

  syslog(LOG_DEBUG, "Setting up signal handlers for parent in PID %d with PGID %d", getpid(), getpgrp());
```

---

## Resumen de Patrones

### Patrón 1: fprintf + perror → syslog
```c
// ANTES
fprintf(stderr, "Error opening file: ");
perror(NULL);

// DESPUÉS
syslog(LOG_ERR, "Error opening file: %m");
```

### Patrón 2: printf → syslog
```c
// ANTES
printf("Server started\n");

// DESPUÉS
syslog(LOG_INFO, "Server started");
```

### Patrón 3: fprintf solo → syslog
```c
// ANTES
fprintf(stderr, "Invalid value: %d\n", value);

// DESPUÉS
syslog(LOG_ERR, "Invalid value: %d", value);
```

### Patrón 4: Niveles de log
```
DEBUG   → Mensajes de configuración
INFO    → Eventos normales, conexiones
NOTICE  → Eventos importantes
WARNING → Errores recuperables
ERR     → Errores de sistema
CRIT    → Errores críticos
```

---

## Verificación de Compilación

```bash
$ cd iterative && make
gcc -Wall -Wextra -std=gnu11 -g -c main.c -o main.o
gcc -Wall -Wextra -std=gnu11 -g -c arguments.c -o arguments.o
gcc -Wall -Wextra -std=gnu11 -g -c server.c -o server.o
gcc -Wall -Wextra -std=gnu11 -g -c utils.c -o utils.o
gcc -Wall -Wextra -std=gnu11 -g -c pi.c -o pi.o
gcc -Wall -Wextra -std=gnu11 -g -c dtp.c -o dtp.o
gcc -Wall -Wextra -std=gnu11 -g -c handlers.c -o handlers.o
gcc -Wall -Wextra -std=gnu11 -g -c signals.c -o signals.o
gcc -Wall -Wextra -std=gnu11 -g -c session.c -o session.o
gcc -o miniftp main.o arguments.o server.o utils.o pi.o dtp.o handlers.o signals.o session.o

✅ COMPILACIÓN EXITOSA - Sin errores ni warnings
```

