#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static volatile sig_atomic_t sigusr1_recibida = 0;

static void manejar_sigusr1(int signo) {
    (void) signo;
    sigusr1_recibida = 1;
}

int main(void) {
    struct sigaction accion;

    accion.sa_handler = manejar_sigusr1;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;

    if (sigaction(SIGUSR1, &accion, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    puts("El proceso enviará SIGUSR1 a sí mismo.");

    if (raise(SIGUSR1) != 0) {
        fputs("raise no pudo generar SIGUSR1.\n", stderr);
        return EXIT_FAILURE;
    }

    if (sigusr1_recibida) {
        puts("SIGUSR1 fue atendida por el manejador.");
    }

    return EXIT_SUCCESS;
}
