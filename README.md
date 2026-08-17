# Guía breve: procesos y señales en C para Linux

## Objetivos

Al finalizar esta guía deberías poder:

- distinguir un programa de un proceso e identificar un proceso mediante su PID;
- reconocer el propósito y las acciones posibles de las señales de Linux;
- enviar señales desde la terminal y desde un programa escrito en C;
- instalar manejadores mediante `sigaction()`;
- comunicar la llegada de una señal al flujo principal de forma segura; y
- bloquear temporalmente una señal y comprender qué significa que quede pendiente.

> **Alcance.** Esta no es una guía de programación de procesos. No se estudian `fork()`, `exec()`, `wait()` ni otros mecanismos de comunicación entre procesos. Los procesos se presentan únicamente como el contexto mínimo para entender las señales.

> **Material complementario.** La presentación [Introducción a señales](doc/signals.pptx) acompaña esta guía con esquemas y explicaciones visuales. El presente documento reúne la lectura, los ejemplos en C y la autoevaluación.

## Requisitos y preparación

Se necesita un sistema GNU/Linux, un compilador C y una terminal. En una terminal ubicada en el directorio de esta guía, compilá todos los ejemplos con:

```bash
make -C src
```

También es posible compilar uno en particular:

```bash
gcc -Wall -Wextra -Wpedantic -std=c11 src/01_sigint_ordenado.c -o bin/01_sigint_ordenado
```

Los ejecutables generados quedan en `bin/`, directorio que no forma parte del material entregable.

---

## 1. El mínimo sobre procesos

Un **programa** es un archivo que contiene instrucciones, por ejemplo el archivo ejecutable que se obtiene al compilar un fuente en C. Un **proceso** es una instancia de ese programa que está siendo ejecutada por el sistema operativo.

Cada proceso tiene un identificador numérico denominado **PID** (*Process ID*). Para verlo desde un programa C se utiliza `getpid()`:

```c
pid_t pid = getpid();
```

Desde la terminal se pueden observar procesos con `ps`. Por ejemplo:

```bash
ps -ef
ps -p 1234
```

El PID será necesario cuando se quiera enviar una señal a un proceso determinado.

Los procesos pueden relacionarse mediante distintos mecanismos de comunicación y coordinación. En esta guía no se desarrollarán esos mecanismos, pero sí se estudiará uno de ellos: las **señales**. Una señal permite notificar un evento a un proceso; por ejemplo, se puede solicitar la finalización de un proceso desde la terminal utilizando el comando `kill` e indicando su PID. Más adelante se verá qué tipos de señales existen, cómo enviarlas y cómo atenderlas desde C.

Probá el primer ejemplo:

```bash
./bin/00_mostrar_pid
```

Anotá el PID que informa y terminá el programa desde otra terminal:

```bash
kill -TERM <PID>
```

---

## 2. ¿Qué es una señal?

Una **señal** es una notificación asíncrona que el kernel entrega a un proceso. Puede ser originada por el teclado, la terminal, otro proceso, el kernel o el propio programa.

Cuando se entrega una señal, el proceso puede:

- finalizar;
- finalizar y generar un *core dump*;
- detenerse;
- continuar su ejecución;
- ignorarla; o
- ejecutar una función manejadora definida por el programa.

El ciclo simplificado es: se genera la señal, el kernel la registra, y cuando puede entregarla aplica su acción configurada. Si hay un manejador, el flujo normal se interrumpe brevemente, se ejecuta ese manejador y luego el programa puede continuar.

### Señales frecuentes

| Señal | Origen o uso habitual | Acción predeterminada |
| --- | --- | --- |
| `SIGINT` | `Ctrl+C` en la terminal | terminar |
| `SIGTERM` | solicitud de finalización (`kill` sin opción) | terminar |
| `SIGKILL` | finalización forzada | terminar |
| `SIGSTOP` | detener forzosamente un proceso | detener |
| `SIGTSTP` | `Ctrl+Z` en la terminal | detener |
| `SIGCONT` | reanudar un proceso detenido | continuar |
| `SIGALRM` | vencimiento de `alarm()` | terminar |
| `SIGUSR1` / `SIGUSR2` | señales reservadas para aplicaciones | terminar |
| `SIGSEGV` | acceso inválido a memoria | terminar y *core dump* |

Los valores numéricos de las señales pueden depender de la plataforma. Por eso, en C se deben utilizar los nombres simbólicos (`SIGINT`, `SIGTERM`, etc.) y no números.

Para consultar las señales reconocidas por el sistema:

```bash
kill -l
```

> `SIGKILL` y `SIGSTOP` son especiales: no se pueden capturar, ignorar ni bloquear. El sistema operativo debe poder aplicarlas siempre.

---

## 3. Enviar señales

### Desde el teclado

Cuando un programa se ejecuta en primer plano:

- `Ctrl+C` genera `SIGINT`.
- `Ctrl+Z` genera `SIGTSTP`.
- `Ctrl+\\` suele generar `SIGQUIT`.

El shell administra los programas que ejecuta como *jobs*. Los comandos `jobs`, `fg` y `bg` permiten consultar, traer al frente o enviar al fondo dichos trabajos.

### Desde el shell

La forma general es:

```bash
kill -SEÑAL PID
```

Por ejemplo:

```bash
kill -INT 1234
kill -TERM 1234
kill -KILL 1234
```

Si no se especifica la señal, `kill PID` envía `SIGTERM`. La opción `-0` no envía una señal: permite comprobar si existe un proceso y si se tienen permisos para señalarlo.

Antes de enviar una señal, verificá cuidadosamente el PID. Una señal enviada al proceso equivocado puede terminar un programa que no se deseaba afectar.

### Desde C

La función `raise()` envía una señal al propio proceso:

```c
raise(SIGUSR1);
```

La función `kill()` envía una señal a un proceso identificado por PID:

```c
kill(pid, SIGUSR1);
```

Ambas devuelven `0` si tuvieron éxito. `kill()` puede fallar, por ejemplo, si el proceso no existe o si el emisor no tiene permisos.

Los ejemplos `03_raise.c` y `04_enviar_sigusr1.c` muestran ambos casos. Para probar el segundo, primero ejecutá `01_sigint_ordenado` en otra terminal, copiá el PID que muestra al iniciar y utilizalo como argumento. Ese programa también atiende `SIGUSR1`.

---

## 4. Configurar el manejo de una señal

La interfaz recomendada en Linux y POSIX es `sigaction()`. Aunque existe `signal()`, su comportamiento histórico no es uniforme entre sistemas Unix, por lo que no se usará en esta guía.

La forma básica es:

```c
struct sigaction accion;

accion.sa_handler = manejador;
sigemptyset(&accion.sa_mask);
accion.sa_flags = 0;

if (sigaction(SIGINT, &accion, NULL) == -1) {
    /* manejar el error */
}
```

- `sa_handler` indica la función que se ejecutará al recibir la señal.
- `sa_mask` indica qué señales se bloquearán mientras se ejecute el manejador.
- `sa_flags` permite configurar opciones adicionales; inicialmente se usa `0`.

Para restaurar la acción predeterminada se puede usar `SIG_DFL`; para ignorar una señal, `SIG_IGN`:

```c
accion.sa_handler = SIG_IGN;
sigaction(SIGINT, &accion, NULL);
```

Ignorar una señal no equivale a bloquearla. Una señal ignorada se descarta; una señal bloqueada queda pendiente y puede entregarse al desbloquearla.

---

## 5. Excepción de la materia: una variable global para señales

Como regla general, en la materia se evita el uso de variables globales. Sin embargo, las señales constituyen una excepción necesaria y acotada.

Un manejador de señales se ejecuta de manera asíncrona: no recibe las variables locales de la función que fue interrumpida. Por ello, la forma simple y segura de comunicar que llegó una señal al programa principal es mediante una variable global de tipo `volatile sig_atomic_t`.

```c
static volatile sig_atomic_t finalizar = 0;

static void manejar_sigint(int signo) {
    (void) signo;
    finalizar = 1;
}
```

`sig_atomic_t` representa un tipo que puede leerse y escribirse de manera atómica respecto de una señal. `volatile` avisa al compilador que su valor puede cambiar fuera del flujo normal del programa.

El manejador solo debe marcar el estado. La lógica real —imprimir, liberar recursos o decidir cómo terminar— se realiza después, desde el flujo normal de `main`.

El ejemplo `01_sigint_ordenado.c` aplica exactamente este patrón.

> Esta es una excepción limitada al intercambio de un estado simple entre un manejador y el programa. No habilita el uso general de variables globales para almacenar el estado de una aplicación.

### ¿Por qué el manejador debe ser mínimo?

Una señal puede interrumpir al programa mientras este se encuentra dentro de una función de biblioteca. Por eso no es seguro invocar desde el manejador funciones que no sean **async-signal-safe**. En particular, no se debe usar `printf()`, `malloc()`, `free()` ni `strlen()` dentro de un manejador.

Una alternativa segura para un mensaje fijo es `write()`:

```c
static void manejador(int signo) {
    const char mensaje[] = "Señal recibida\\n";
    (void) signo;
    write(STDOUT_FILENO, mensaje, sizeof mensaje - 1);
}
```

De todos modos, para los ejemplos de esta guía se prefiere que el manejador simplemente modifique una bandera global.

---

## 6. Esperar una señal con `pause()` y usar alarmas

`pause()` suspende el proceso hasta que llegue una señal que no sea ignorada y se ejecute su acción. El ejemplo `02_alarma.c` configura un manejador de `SIGALRM`, programa una alarma y espera.

```c
alarm(5);   /* SIGALRM dentro de cinco segundos */
pause();
```

`alarm()` recibe una cantidad de segundos. Una nueva llamada reemplaza la alarma anterior; `alarm(0)` la cancela.

---

## 7. Bloquear señales temporalmente

En algunas operaciones breves se necesita evitar que una señal interrumpa el programa. Para eso se modifica la **máscara de señales** mediante `sigprocmask()`.

Primero se construye un conjunto `sigset_t` sin manipularlo directamente:

```c
sigset_t conjunto;

sigemptyset(&conjunto);
sigaddset(&conjunto, SIGUSR1);
sigprocmask(SIG_BLOCK, &conjunto, NULL);
```

Las operaciones más usadas son:

| Función / constante | Propósito |
| --- | --- |
| `sigemptyset` | iniciar un conjunto vacío |
| `sigfillset` | incluir todas las señales bloqueables |
| `sigaddset` | agregar una señal al conjunto |
| `sigdelset` | quitar una señal del conjunto |
| `sigismember` | consultar si una señal pertenece al conjunto |
| `SIG_BLOCK` | agregar el conjunto a la máscara actual |
| `SIG_UNBLOCK` | retirar el conjunto de la máscara actual |
| `SIG_SETMASK` | reemplazar la máscara completa |

Si una señal bloqueada se genera, queda **pendiente**. Al desbloquearla, el kernel puede entregarla. El ejemplo `05_bloquear_sigusr1.c` bloquea `SIGUSR1`, la genera con `raise()` y luego la desbloquea para observar que el manejador se ejecuta recién en ese momento.

No se deben bloquear señales por más tiempo del necesario. Además, `SIGKILL` y `SIGSTOP` no se pueden bloquear.

---

## 8. Ejemplos y recorrido sugerido

| Archivo | Concepto principal | Ejecución |
| --- | --- | --- |
| `src/00_mostrar_pid.c` | PID y finalización con `SIGTERM` | `./bin/00_mostrar_pid` |
| `src/01_sigint_ordenado.c` | `sigaction`, `SIGINT` / `SIGUSR1` y bandera global | `./bin/01_sigint_ordenado` + `Ctrl+C` o `./bin/04_enviar_sigusr1 <PID>` |
| `src/02_alarma.c` | `alarm`, `SIGALRM` y `pause` | `./bin/02_alarma` |
| `src/03_raise.c` | envío de señal al propio proceso | `./bin/03_raise` |
| `src/04_enviar_sigusr1.c` | `kill` desde C | `./bin/04_enviar_sigusr1 <PID>` |
| `src/05_bloquear_sigusr1.c` | máscara, bloqueo y señal pendiente | `./bin/05_bloquear_sigusr1` |

---

## 9. Errores frecuentes

- Usar el número de una señal en lugar de su constante simbólica.
- Intentar capturar, ignorar o bloquear `SIGKILL` o `SIGSTOP`.
- Realizar trabajo complejo dentro de un manejador.
- Usar `printf()` dentro de un manejador.
- Confundir bloquear una señal con ignorarla.
- Olvidar inicializar `sa_mask` con `sigemptyset()`.
- Enviar `kill` a un PID sin comprobarlo.
- No verificar el valor de retorno de funciones del sistema, como `sigaction()`, `kill()` o `sigprocmask()`.

---

## Referencias

- `man 7 signal`
- `man 2 sigaction`
- `man 2 kill`
- `man 2 pause`
- `man 2 sigprocmask`
- `man 7 signal-safety`

---

## 10. Autoevaluación

Respondé las preguntas sin consultar la guía. Luego verificá tus respuestas con la sección de respuestas.

### Parte A — Conceptos

1. ¿Cuál es la diferencia entre un programa y un proceso?
2. ¿Qué es un PID y para qué se utiliza al trabajar con señales?
3. ¿Por qué se recomienda usar `SIGINT` en vez de su valor numérico?
4. Nombrá dos fuentes posibles de señales.
5. ¿Qué diferencia hay entre ignorar una señal y bloquearla?
6. ¿Qué sucede con una señal bloqueada que se genera durante el bloqueo?
7. ¿Qué señales no pueden capturarse, ignorarse ni bloquearse?

### Parte B — Lectura de código

8. ¿Qué señal genera normalmente `Ctrl+C` sobre un proceso que está en primer plano?
9. ¿Qué comportamiento tiene `kill PID` si no se indica una señal?
10. ¿Qué función permite enviar una señal al propio proceso?
11. ¿Qué función permite indicar la acción a realizar ante la llegada de una señal?
12. ¿Qué representa la variable `senal_recibida` del ejemplo `01_sigint_ordenado.c`?
13. ¿Por qué esa variable es global y de tipo `volatile sig_atomic_t`?
14. ¿Por qué no se debe usar `printf()` dentro de un manejador de señales?

### Parte C — Aplicación

15. Modificá `02_alarma.c` para que la alarma ocurra luego de 10 segundos.
16. Ejecutá `00_mostrar_pid.c` y finalizalo con `SIGTERM` desde otra terminal.
17. Ejecutá `01_sigint_ordenado.c` y comprobá que `Ctrl+C` no termina el proceso inmediatamente, sino que permite una salida ordenada.
18. Ejecutá `05_bloquear_sigusr1.c`. Explicá por qué la primera consulta informa que el manejador todavía no se ejecutó.
19. Escribí un programa que ignore `SIGINT` durante cinco segundos y luego restaure su acción predeterminada.

### Respuestas orientativas

1. Un programa es un archivo con instrucciones; un proceso es una instancia de ese programa en ejecución.
2. Es el identificador numérico de un proceso; permite indicar el destinatario de `kill()` o del comando `kill`.
3. Porque los números pueden variar según el sistema, mientras que las constantes simbólicas expresan claramente la intención.
4. El teclado, otro proceso, el kernel, una alarma o el propio programa.
5. Ignorar descarta la señal cuando se entrega; bloquear difiere su entrega y puede dejarla pendiente.
6. Queda pendiente y puede entregarse cuando se desbloquee.
7. `SIGKILL` y `SIGSTOP`.
8. `SIGINT`.
9. Envía `SIGTERM`.
10. `raise()`.
11. `sigaction()`.
12. Es una bandera que el manejador modifica para comunicar al flujo principal qué señal se recibió.
13. Es la excepción acotada para comunicar un estado simple desde el manejador. `sig_atomic_t` permite un acceso atómico respecto de señales y `volatile` evita que el compilador suponga que el valor no cambia fuera del flujo normal.
14. Porque no es una función async-signal-safe: la señal podría interrumpir al programa mientras la biblioteca ya está usando recursos internos relacionados.
15. Reemplazar `alarm(5)` por `alarm(10)`.
16. Debe finalizar por la acción predeterminada de `SIGTERM`.
17. El manejador solo modifica la bandera; `main` imprime el mensaje y termina luego de salir del bucle.
18. `SIGUSR1` se generó mientras estaba bloqueada, por eso quedó pendiente. Al desbloquearla, el kernel puede entregarla y se ejecuta el manejador.
19. La solución debe configurar `sa_handler = SIG_IGN`, esperar cinco segundos y luego reinstalar `SIG_DFL` mediante `sigaction()`.
