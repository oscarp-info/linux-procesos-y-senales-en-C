#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static volatile sig_atomic_t alarma_recibida = 0;

static void manejar_alarma(int signo) {
    (void) signo;
    alarma_recibida = 1;
}

int main(void) {
    struct sigaction accion;

    accion.sa_handler = manejar_alarma;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;

    if (sigaction(SIGALRM, &accion, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    puts("Se programó una alarma para dentro de 5 segundos.");
    alarm(5);

    while (!alarma_recibida) {
        pause();
    }

    puts("Se recibió SIGALRM.");
    return EXIT_SUCCESS;
}
