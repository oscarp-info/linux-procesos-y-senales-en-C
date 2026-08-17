#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static volatile sig_atomic_t sigusr1_recibida = 0;

static void manejar_sigusr1(int signo) {
    (void) signo;
    sigusr1_recibida = 1;
}

int main(void) {
    struct sigaction accion;
    sigset_t conjunto;

    accion.sa_handler = manejar_sigusr1;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;

    if (sigaction(SIGUSR1, &accion, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    if (sigemptyset(&conjunto) == -1 || sigaddset(&conjunto, SIGUSR1) == -1) {
        perror("sigset");
        return EXIT_FAILURE;
    }

    if (sigprocmask(SIG_BLOCK, &conjunto, NULL) == -1) {
        perror("sigprocmask (bloquear)");
        return EXIT_FAILURE;
    }

    puts("SIGUSR1 está bloqueada. Se generará con raise().");
    if (raise(SIGUSR1) != 0) {
        fputs("raise no pudo generar SIGUSR1.\n", stderr);
        return EXIT_FAILURE;
    }

    printf("¿Se ejecutó el manejador? %s\n",
           sigusr1_recibida ? "sí" : "no: la señal está pendiente");

    puts("Se desbloqueará SIGUSR1.");
    if (sigprocmask(SIG_UNBLOCK, &conjunto, NULL) == -1) {
        perror("sigprocmask (desbloquear)");
        return EXIT_FAILURE;
    }

    printf("¿Se ejecutó el manejador? %s\n",
           sigusr1_recibida ? "sí" : "no");
    return EXIT_SUCCESS;
}
