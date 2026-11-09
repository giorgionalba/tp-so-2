# TP2 — Sistemas Operativos

Kernel monolítico de 64 bits con administración de memoria, procesos, scheduling, sincronización e IPC. Está construido sobre la base x64BareBones del TP de Arquitectura de Computadoras (ITBA).

---

## Compilación y ejecución

### Requisitos

- [Docker](https://docs.docker.com/get-docker/), con la imagen de la cátedra `agodio/itba-so-multiarch:3.1`, que es obligatoria para compilar.
- [QEMU](https://www.qemu.org/download/) (`qemu-system-x86_64`) para ejecutar.

```bash
docker pull agodio/itba-so-multiarch:3.1
```

### Compilar

`compile.sh` crea la primera vez un contenedor `tp2-so` con la imagen de la cátedra. Dentro del contenedor ejecuta la regla pedida del Makefile raíz, que también compila el Toolchain.

```bash
./compile.sh          # make all: compila con el memory manager propio
./compile.sh buddy    # make buddy: compila con el buddy system
./compile.sh test     # make test: tests unitarios del kernel (CuTest)
./compile.sh clean    # make clean
./compile.sh shell    # terminal dentro del contenedor
```

Desde el host también se puede usar el Makefile raíz, con reglas propias para todo lo que no es compilar:

| Regla | Qué hace |
| --- | --- |
| `make pull` | Descarga la imagen de la cátedra. |
| `make docker` | Compila dentro del contenedor (`./compile.sh`). |
| `make docker-buddy` | Compila con el buddy system dentro del contenedor (`./compile.sh buddy`). |
| `make docker-shell` | Abre una terminal dentro del contenedor. |
| `make run` | Ejecuta la imagen en QEMU (`./run.sh`). |
| `make gdb` | Ejecuta QEMU detenido, esperando a gdb (`./run.sh gdb`). |

Las reglas `make`, `make all` y `make buddy` solo compilan. Al cambiar de memory manager no hace falta `make clean`: el Makefile del kernel detecta el cambio y recompila.

El contenedor `tp2-so` monta el directorio desde el que se creó. Si existe uno creado desde otra copia del repositorio, hay que borrarlo con `docker rm -f tp2-so` para que `compile.sh` compile esta copia.

### Ejecutar

```bash
./run.sh              # ejecuta la imagen en QEMU
./run.sh gdb          # QEMU detenido, esperando a gdb en el puerto 1234
./run.sh int          # muestra las interrupciones que ocurren (qemu -d int)
```

La imagen generada es `Image/x64BareBonesImage.qcow2`.

---

## Instrucciones de replicación

### Comandos de la shell

La shell es el proceso `sh`. Todos los comandos son procesos de usuario: la shell crea uno por comando con la syscall de creación de procesos (dos si se conectan con un pipe). Por eso cualquier comando se puede correr en background y conectar con un pipe, por ejemplo `ps | wc` o `mem &`.

| Comando | Parámetros | Descripción |
| --- | --- | --- |
| `help` | — | Lista los comandos disponibles y, en un apartado propio, los tests de la cátedra. |
| `clear` | — | Limpia la pantalla. |
| `echo` | `<texto>` | Imprime el texto. |
| `mem` | — | Imprime la memoria total, usada y libre para los procesos, sin contar la reserva del kernel. |
| `ps` | — | Lista los procesos: nombre, PID, PID del padre, estado, prioridad, stack pointer, base pointer y si está en foreground. |
| `kill` | `<pid>` | Mata un proceso. La shell no se puede matar. |
| `nice` | `<pid> <prioridad>` | Cambia la prioridad de un proceso (0 a 2). |
| `block` | `<pid>` | Alterna un proceso entre bloqueado y listo. |
| `loop` | — | Imprime su PID con un saludo cada ~2 segundos, con espera activa. |
| `cat` | — | Imprime la entrada estándar tal como la recibe, hasta EOF. |
| `red` | — | Como `cat`, pero imprime en rojo. Sirve para distinguir la salida de cada lado de un pipe. |
| `wc` | — | Cuenta las líneas de la entrada estándar e imprime el total al recibir EOF. |
| `filter` | — | Imprime la entrada estándar sin sus vocales. |
| `mvar` | `<escritores> <lectores>` | Problema de múltiples lectores y escritores sobre una variable compartida (1 a 26 escritores, 1 a 6 lectores). Crea a los participantes en background y termina enseguida. |
| `pread` | `<nombre>` | Abre un pipe con nombre para lectura y lo imprime hasta EOF. Si no hay ningún escritor todavía, espera (bloqueado, sin busy waiting) a que alguien abra ese nombre para escritura. |
| `pwrite` | `<nombre>` | Abre un pipe con nombre para escritura y vuelca en él la entrada estándar. Si no hay ningún lector todavía, espera a que alguien abra ese nombre para lectura. |

### Tests de la cátedra

Se ejecutan como procesos de usuario, en foreground o en background (agregando `&`). `test_mm` y `test_proc` son ciclos infinitos: se cortan con `Ctrl + C` en foreground o con `kill <pid>` en background.

| Test | Parámetros | Descripción |
| --- | --- | --- |
| `test_mm` | `<bytes máximos>` | Pide y libera bloques aleatorios y verifica que no se solapen. Solo imprime si hay errores. Si el parámetro supera la memoria libre, no arranca y avisa por qué. |
| `test_proc` | `<procesos máximos>` | Crea, bloquea, desbloquea y mata procesos al azar. Solo imprime si hay errores. |
| `test_prio` | `<valor máximo>` | Tres procesos cuentan hasta el valor, primero con igual prioridad y después con prioridades distintas. |
| `test_sync` | `<incrementos> <usar semáforos: 1 o 0>` | Pares de procesos incrementan y decrementan una variable global. Con semáforos el resultado final es 0. Crea siempre 2 pares: el test de la cátedra fija la cantidad y no recibe ese parámetro. |

### Caracteres especiales

| Símbolo | Uso | Ejemplo |
| --- | --- | --- |
| `&` | Al final de la línea: ejecuta en background, sin ceder el foreground. | `loop &` |
| `\|` | Conecta la salida estándar del primer programa con la entrada estándar del segundo. Admite hasta 2 programas. | `cat \| wc` |

### Atajos de teclado

| Atajo | Efecto |
| --- | --- |
| `Ctrl + C` | Mata a todos los procesos del trabajo en foreground y descarta las teclas pendientes. |
| `Ctrl + D` | Envía EOF al proceso que lee de la terminal. |

### Ejemplos

- **Procesos y scheduling:** `loop &` y después `ps`. Sobre su PID: `nice <pid> 2` cambia la columna PRIO, `block <pid>` lo bloquea y otro `block <pid>` lo reanuda, y `kill <pid>` lo saca de `ps`. `loop` en foreground se corta con `Ctrl + C`.
- **Memoria:** `mem` antes y mientras corre otro proceso. La memoria usada crece con cada proceso y baja cuando termina.
- **Pipes y EOF:** `cat | filter`: lo que se escribe sale sin vocales, y `Ctrl + D` termina a los dos. `wc`, escribir dos líneas y `Ctrl + D`: imprime `2`. `loop | filter`: el saludo sale sin vocales, y `Ctrl + C` mata a los dos.
- **Pipes con nombre:** `pread canal &` queda bloqueado esperando un escritor. Con `pwrite canal`, lo que se escribe aparece del otro lado, y `Ctrl + D` termina a los dos.
- **Semáforos, con `mvar`:** las esperas son aleatorias, así que puede aparecer algún cruce aislado. Los PIDs salen de `ps`.
  - `mvar 2 2`: `ABABAB…`, con cada lector en su color.
  - `mvar 3 2`: `ABCABC…`.
  - `kill` al escritor B: desde ahí, solo `A`.
  - `kill` al lector rojo: sigue `ABAB…`, todo en verde.
  - `mvar 2 1` y `nice <pid de B> 2`: tandas de `B` entre las `A`.

---

## Decisiones de diseño

### Memoria

- **Dos memory managers con una misma interfaz** (`memoryManager.h`), elegidos en tiempo de compilación: uno propio (lista circular de bloques libres al estilo K&R, con *next fit* y fusión al liberar) y un buddy system (potencias de 2 desde 64 bytes).
- Reciben por parámetro la memoria que administran, así que los dos se prueban con los mismos tests unitarios, sin hardware.

### Procesos y scheduling

- **Tabla de procesos:** arreglo estático de 64 PCBs. Los PIDs no se reutilizan.
- **Shell:** es el proceso 0 (`sh`). La crea el kernel al arrancar y, si falla por una excepción, la reinicia.
- **Stack:** cada proceso, incluida la shell, recibe 16 KiB del memory manager.
- **Scheduler:** Round Robin con prioridades de 0 a 2. Un proceso con prioridad `p` corre `p + 1` ticks seguidos, y todos los procesos listos reciben un turno en cada vuelta, así que no hay inanición. Si no hay ninguno listo, corre `idle`.
- **Cambio de contexto:** en assembly, desde el handler del timer o, al bloquearse o ceder la CPU, con una interrupción por software (`int 81h`).
- **Terminación:** un proceso libera sus descriptores, semáforos y memoria, y queda como zombie hasta que su padre hace `wait`. Sus hijos quedan huérfanos, y los zombies huérfanos se liberan solos.
- **Foreground:** los procesos de una misma línea forman un trabajo. Solo el trabajo en foreground lee de la terminal; en background, leer de la terminal devuelve EOF.
- **Color de fuente:** es de cada proceso y no se hereda. Se aplica a lo que escribe en pantalla y al eco de lo que lee del teclado.

### Sincronización

- Los semáforos usan un spinlock con `xchg` para garantizar la atomicidad. Quienes esperan quedan bloqueados en una cola, sin busy waiting.
- Un `post` le entrega el token directamente a quien despierta. Si ese proceso muere antes de usarlo, el token se devuelve.
- Los semáforos se identifican por nombre, para que procesos no relacionados los compartan.

### IPC

- **Pipes unidireccionales** de 512 bytes, con lectura y escritura bloqueantes. Sin escritores, la lectura devuelve EOF (0); sin lectores, la escritura falla (-1).
- **Pipes con nombre** para procesos no relacionados y **anónimos** para la shell. Abrir uno con nombre espera, sin busy waiting, a que exista el extremo contrario.
- **Tabla de file descriptors por proceso** (8 entradas), heredada del padre: `read` y `write` resuelven en el kernel si el descriptor apunta a la terminal o a un pipe. Por eso un programa funciona igual en los dos casos.

### Calidad y tests

- Módulos chicos con tipos opacos. Lo que depende del hardware se inyecta detrás de interfaces, y por eso casi todo el kernel tiene tests unitarios con CuTest (`make test`).
- PVS-Studio no reporta errores reales. Los falsos positivos y los avisos en los tests de la cátedra están justificados en [ANALISIS_ESTATICO.md](ANALISIS_ESTATICO.md).

---

## Limitaciones

- Máximo de 64 procesos vivos o zombies a la vez.
- Máximo de 8 file descriptors por proceso, 16 pipes y 16 semáforos con nombre.
- Los últimos 4 MiB de memoria quedan reservados para el kernel: el `malloc` de un programa falla antes de ocuparlos. Así la shell sigue pudiendo crear procesos, como `kill`, aunque un programa intente ocupar toda la memoria. `mem` no cuenta esa reserva, así que `test_mm` no arranca si se le pide más de lo disponible. Si el parámetro queda justo en el límite, los encabezados de cada bloque pueden hacer que no entre: ahí sigue reintentando sin imprimir nada, y se corta con `Ctrl + C` o `kill`.
- El pipe de la shell conecta como máximo 2 programas.
- Prioridades de 0 a 2. A mayor número, más CPU (es al revés que el `nice` de Unix).

---

## Problemas encontrados

- **Alineación en el buddy system:** las asignaciones no quedaban alineadas a 16 bytes. Se alinearon.
- **Color de fuente compartido:** con un color global, un proceso podía imprimir en el color que había dejado otro, y `cat | red &` dejaba toda la terminal en rojo. Ahora cada proceso tiene su color.

---

## Citas de código y uso de IA

- La base del proyecto es [x64BareBones](https://bitbucket.org/RowDaBoat/x64barebones), de Rodrigo Rearden (RowDaBoat) y Augusto Nizzo McIntosh, junto con el TP de Arquitectura de Computadoras del grupo.
- El memory manager propio se basa en el `malloc` de *The C Programming Language* (Kernighan y Ritchie, sección 8.7).
- Los tests `test_*` son de la cátedra. Solo se cambió: los stubs de `syscall.c`, los `TODO` y un `return 0;` en `test_prio`, y una validación del parámetro en `test_mm`, marcada por la cátedra en consulta. `test_sync` toma 2 parámetros, como confirmó la cátedra por mail.
- Usamos Claude Code (Anthropic) como asistente para revisar código, proponer refactors y escribir tests y documentación. Todo cambio se revisó antes de incorporarlo.

---

## Estructura del proyecto

```
.
├── Bootloader/              # Pure64 y BMFS
├── Kernel/
│   ├── kernel.c             # Arranque: memoria, registros de IPC, procesos, IDT y shell
│   ├── asm/                 # Interrupciones, cambio de contexto e idle
│   ├── C/
│   │   ├── arch/            # CPU, PIC, IDT
│   │   ├── drivers/         # Video, teclado, timer
│   │   ├── interrupts/      # Excepciones e IRQs
│   │   ├── ipc/             # Pipes y registros de pipes y semáforos
│   │   ├── lib/             # Colas y utilidades de strings y memoria
│   │   ├── memory/          # Memory manager propio y buddy system
│   │   ├── process/         # Tabla de procesos, scheduler, process manager, descriptores
│   │   ├── sync/            # Spinlock, semáforo, cola de espera
│   │   └── syscalls/        # Dispatcher y syscalls por área
│   └── tests/               # Tests unitarios (CuTest)
├── Shared/include/          # ABI compartida entre kernel y userland
├── Userland/SampleCodeModule/
│   ├── shell/               # Shell y parser de la línea de comandos
│   ├── programs/            # Comandos de la shell y tabla de programas
│   ├── libc/                # stdio, string y formateo propios
│   ├── syscalls/            # Wrappers de syscalls
│   └── tests/               # Tests de la cátedra
├── Toolchain/               # ModulePacker
├── Image/
├── compile.sh
└── run.sh
```

---

## Autores

- Giorgio Nalbandian
- Santino Ravano
- Maria Rosario Assad

Instituto Tecnológico de Buenos Aires (ITBA).
