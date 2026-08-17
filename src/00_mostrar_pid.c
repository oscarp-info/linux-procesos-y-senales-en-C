#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>

int main(void) {
    printf("PID del proceso: %ld\n", (long) getpid());
    printf("Ejecute: kill -TERM <PID> desde otra terminal.\n");

    for (;;) {
        pause();
    }
}
