#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Excepción acotada: permite que el manejador informe un evento a main. */
static volatile sig_atomic_t senal_recibida = 0;

static void manejar_senal(int signo) {
    senal_recibida = signo;
}

int main(void) {
    struct sigaction accion;

    accion.sa_handler = manejar_senal;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;

    if (sigaction(SIGINT, &accion, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    if (sigaction(SIGUSR1, &accion, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    printf("PID: %ld\n", (long) getpid());
    puts("Presione Ctrl+C o envíe SIGUSR1 para finalizar.");

    while (senal_recibida == 0) {
        pause();
    }

    printf("Se recibió la señal %d. Finalización ordenada.\n", senal_recibida);
    return EXIT_SUCCESS;
}
