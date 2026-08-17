#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

int main(int argc, char *argv[]) {
    char *fin;
    long valor_pid;
    pid_t pid;

    if (argc != 2) {
        fprintf(stderr, "Uso: %s <PID>\n", argv[0]);
        return EXIT_FAILURE;
    }

    errno = 0;
    valor_pid = strtol(argv[1], &fin, 10);
    if (errno != 0 || *fin != '\0' || valor_pid <= 0) {
        fprintf(stderr, "El PID debe ser un entero positivo.\n");
        return EXIT_FAILURE;
    }

    pid = (pid_t) valor_pid;
    if (kill(pid, SIGUSR1) == -1) {
        perror("kill");
        return EXIT_FAILURE;
    }

    printf("Se envió SIGUSR1 al proceso %ld.\n", valor_pid);
    return EXIT_SUCCESS;
}
