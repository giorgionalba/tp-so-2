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

`kill`, `nice` y `block` validan sus argumentos como en Unix: si el PID o la prioridad no es un número entero no negativo (por ejemplo `abc` o `12abc`), imprimen `<comando>: <argumento>: invalid pid` o `invalid priority` y no hacen nada.

### Tests de la cátedra

Se ejecutan como procesos de usuario, en foreground o en background (agregando `&`). `test_mm` y `test_proc` son ciclos infinitos: se cortan con `Ctrl + C` en foreground o con `kill <pid>` en background. `kill` mata solo a ese proceso: los hijos de `test_proc`, `test_prio` y `test_sync` quedan huérfanos y siguen corriendo.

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
| `\|` | Conecta la salida estándar del primer programa con la entrada estándar del segundo. Admite hasta 2 programas. | `p1 \| p2` |

### Atajos de teclado

| Atajo | Efecto |
| --- | --- |
| `Ctrl + C` | Mata a todos los procesos del trabajo en foreground y descarta las teclas pendientes. |
| `Ctrl + D` | Envía EOF al proceso que lee de la terminal. |

### Ejemplos

- **Tests en foreground y en background**
  - `test_mm 1000000`: no imprime nada mientras no haya errores. `Ctrl + C` lo corta y vuelve el prompt.
  - `test_mm 1000000 &` y después `mem` varias veces: la memoria usada varía mientras el test corre. `ps` lo muestra como `bg`, y `kill <pid>` lo termina.
  - `test_mm 900000000` (más que la memoria libre, según `mem`): no arranca, avisa cuánto se pidió y cuánto hay libre, y vuelve el prompt.
  - `test_proc 10` y `test_proc 10 &`: igual que `test_mm`. Con `ps` se ven los `endless_loop` que crea y mata. Después de `kill <pid>` sobre `test_proc`, sus `endless_loop` siguen en `ps`.
  - `test_prio 100000000`: en la segunda y la tercera tanda termina primero el proceso de prioridad 2.
  - `test_sync 10000 1 &`: la shell sigue disponible y al rato imprime `Final value: 0`.
- **Pipes y EOF**
  - `cat`, escribir unas líneas y `Ctrl + D`: cada línea se repite y el proceso termina.
  - `wc`, escribir tres líneas y `Ctrl + D`: imprime `3`.
  - `cat | filter`: lo que se escribe sale sin vocales. `Ctrl + D` termina a los dos.
  - `loop | filter`: el saludo de `loop` sale sin vocales. `Ctrl + C` mata a los dos procesos del pipe.
  - `cat | wc` y `Ctrl + D`: `wc` cuenta las líneas que pasaron por el pipe.
  - `cat | red`: la salida pasa por el pipe y sale en rojo.
  - `red | cat`: lo tipeado se ve en rojo, pero la salida sale con el color normal, porque la escribe `cat`.
  - `loop | filter &`: el pipe corre en background y la shell sigue disponible.
- **Pipes con nombre, entre procesos no relacionados**
  - `pread canal &`: queda bloqueado esperando a que alguien escriba en "canal". `ps` lo muestra como `bg`, bloqueado en la apertura.
  - `pwrite canal`: al abrir, despierta al `pread` que esperaba. Lo que se escribe acá aparece del otro lado; `Ctrl + D` termina a `pwrite`.
  - En el otro orden también funciona: `pwrite canal &` primero y `pread canal` después.
- **Procesos y scheduling**
  - `loop &` dos veces y después `ps`: hay dos procesos `loop` en background, intercalando sus saludos.
  - `nice <pid> 2` sobre uno de los `loop` y después `ps`: la columna PRIO cambia.
  - `block <pid>`: el `loop` deja de saludar. El segundo `block <pid>` lo reanuda.
  - `kill <pid>`: el proceso desaparece de `ps`.
  - `loop` en foreground y `Ctrl + C`: la shell recupera el prompt.
- **Memoria:** `mem` antes y después de lanzar procesos. La memoria usada crece con cada proceso (stack y argumentos) y vuelve a bajar cuando terminan.
- **Sincronización:** `test_sync 10000 0` da distintos resultados en cada ejecución. `test_sync 10000 1` siempre termina en 0.
- **`mvar`**, según la tabla de la consigna:
  - `mvar 2 2` → `ABABAB…`, con cada lector en su color.
  - `mvar 3 2` → `ABCABC…`.
  - `mvar 2 2` y `kill` al escritor B → `ABABAAAA…`.
  - `mvar 2 2` y `kill` al lector rojo → sigue `ABAB…`, todo en verde.
  - `mvar 2 1` y `nice <pid de B> 2` → `ABABBBABBB…`.

  Los pids salen de `ps`. Los participantes se llaman `mvar_writer_A`, `mvar_writer_B`, …, `mvar_reader_red`, `mvar_reader_green`, …

---

## Decisiones de diseño

### Memoria

- **Dos memory managers con una misma interfaz** (`memoryManager.h`), elegidos en tiempo de compilación por el Makefile del kernel:
  - **Propio** (`memoryManager.c`): lista circular de bloques libres al estilo K&R, con *next fit* y fusión de bloques contiguos al liberar.
  - **Buddy system** (`buddyMemoryManager.c`): bloques en potencias de 2 desde 64 bytes, alineados a 16 bytes.
- El memory manager recibe por parámetro la memoria que administra. Gracias a eso los dos se prueban con los mismos tests unitarios sin hardware.
- El heap del kernel arranca en `0x600000` y se extiende hasta el final de la RAM informada por el bootloader.

### Procesos y scheduling

- **Tabla de procesos:** arreglo estático de 64 PCBs. Los PIDs crecen siempre y no se reutilizan.
- **Shell:** es el proceso 0 y se llama `sh`. La crea el kernel al arrancar, ejecutando el módulo de userland.
- **Stack y argumentos:** cada proceso nuevo recibe un stack propio de 16 KiB y una copia de sus argumentos, ambos pedidos al memory manager.
- **Scheduler: Round Robin con prioridades.** La prioridad (0 a 2) define la longitud del quantum: un proceso con prioridad `p` corre `p + 1` ticks seguidos (~55 ms por tick). Todos los procesos listos reciben un turno en cada vuelta, así que no hay inanición. Si no hay ningún proceso listo, corre un proceso `idle` que hace `hlt`.
- **Cambio de contexto:** se hace en assembly. El handler del timer guarda los registros, llama a `schedule(rsp)` y continúa en el stack del proceso elegido. Al bloquearse o al ceder la CPU, un proceso fuerza el cambio con una interrupción por software (`int 81h`).
- **Terminación:** al terminar o morir, un proceso libera sus descriptores y semáforos, deja huérfanos a sus hijos y despierta al padre si lo estaba esperando. Queda como zombie hasta que el padre hace `wait`. Los zombies huérfanos se liberan solos.
- **Trabajos y foreground:** los procesos de una misma línea de la shell forman un trabajo. Solo el trabajo en foreground lee de la terminal; un proceso en background que lee de la terminal recibe EOF. Cuando termina el último proceso del trabajo, el foreground vuelve a la shell.

### Sincronización

- Los semáforos usan un spinlock con `xchg` (`atomicExchange`) para garantizar la atomicidad.
- Los procesos que esperan quedan bloqueados en una cola de espera: no hay busy waiting.
- **Entrega directa del token:** un `post` despierta a un proceso de la cola y le pasa el token. Así ningún otro proceso puede robarlo antes de que el despertado vuelva a correr.
- **Semáforos con nombre:** se registran por nombre (hasta 16, con nombres de hasta 31 caracteres) para que procesos no relacionados los compartan. El registro guarda qué procesos tienen abierto cada semáforo y libera los de un proceso cuando muere. Si el proceso muere después de haber recibido el token y antes de usarlo, el token se devuelve.

### IPC

- **Pipes unidireccionales** con un buffer circular de 512 bytes. La lectura y la escritura se bloquean en colas de espera.
- **Fin de un pipe:** sin escritores, la lectura devuelve EOF (0). Sin lectores, la escritura falla (-1). No se usan señales.
- **Pipes con nombre** (hasta 16, con nombres de hasta 31 caracteres) para procesos no relacionados, y **pipes anónimos** para la shell. Abrir un pipe con nombre se bloquea (en una cola de espera propia, sin busy waiting) hasta que exista el extremo contrario, como un FIFO de Unix — así `pread`/`pwrite` funcionan en cualquier orden. Un pipe se libera cuando no le quedan extremos abiertos.
- **Tabla de file descriptors por proceso** (8 entradas): `read` y `write` resuelven en el kernel si el descriptor apunta a la terminal o a un pipe. Por eso un programa funciona igual conectado a un pipe que ejecutado solo.
- **Herencia de descriptores:** un proceso hereda los descriptores de su padre, y quien lo crea puede elegir su stdin y su stdout. La shell usa esto para conectar `p1 | p2`.

### Calidad y tests

- Módulos chicos con tipos opacos (`typedef struct XCDT *XADT`).
- Lo que depende del hardware (bloqueo de procesos, memoria, teclado) se inyecta detrás de interfaces. Así casi todo el kernel tiene tests unitarios con CuTest que corren en el host sin QEMU (`make test`).
- PVS-Studio no reporta errores reales. Los falsos positivos y los avisos en los tests de la cátedra están justificados en [ANALISIS_ESTATICO.md](ANALISIS_ESTATICO.md).

---

## Limitaciones

- Máximo de 64 procesos vivos o zombies a la vez.
- Máximo de 8 file descriptors por proceso, 16 pipes y 16 semáforos con nombre.
- Los últimos 4 MiB de memoria quedan reservados para el kernel: el `malloc` de un programa falla antes de ocuparlos. Así la shell sigue pudiendo crear procesos, como `kill`, aunque un programa intente ocupar toda la memoria. `mem` no cuenta esa reserva, así que `test_mm` no arranca si se le pide más de lo disponible. Si el parámetro queda justo en el límite, los encabezados de cada bloque pueden hacer que no entre: ahí sigue reintentando sin imprimir nada, y se corta con `Ctrl + C` o `kill`.
- El pipe de la shell conecta como máximo 2 programas.
- Prioridades de 0 a 2. A mayor número, más CPU (es al revés que el `nice` de Unix).
- No hay protección de memoria entre procesos: todos comparten el mismo espacio de direcciones.
- Si un proceso muere en medio de una sección crítica, es decir entre su `wait` y su `post`, el semáforo no recupera ese `post`.
- `kill` mata solo al proceso indicado. Sus hijos quedan huérfanos y siguen corriendo (por ejemplo, los `endless_loop` de `test_proc`); se ven con `ps` y se matan con `kill`.

---

## Problemas encontrados

- **EOI del PIC:** si una interrupción terminaba en un cambio de contexto, el EOI no llegaba a enviarse y el PIC dejaba de mandar interrupciones. Se envía el EOI antes de despachar la interrupción.
- **Alineación en el buddy system:** las asignaciones no quedaban alineadas a 16 bytes. Se alinearon.
- **Lectores de stdin:** con varios procesos esperando el teclado, algunos quedaban sin despertar. Ahora los lectores esperan en una cola y cada tecla despierta al primero que sigue esperando.
- **Foreground:** la shell no recuperaba el foreground cuando terminaba su hijo directo.
- **`Ctrl + C`:** dejaba teclas pendientes en el buffer, que leía el siguiente proceso. Ahora se descartan.
- **Token perdido:** si moría un proceso al que un `post` ya había despertado con el token, el token se perdía y el resto quedaba bloqueado. Ahora se devuelve al semáforo.
- **`test_mm` con más memoria de la disponible:** los `malloc` grandes fallaban y el test reintentaba en silencio para siempre, parecía colgado. La cátedra lo marcó en la clase de consulta: hay que avisar en vez de reintentar para siempre. Se agregó una validación al principio de `test_mm`, antes del loop, que compara el parámetro contra la memoria libre.

---

## Citas de código y uso de IA

- La base del proyecto es [x64BareBones](https://bitbucket.org/RowDaBoat/x64barebones), de Rodrigo Rearden (RowDaBoat) y Augusto Nizzo McIntosh, junto con el TP de Arquitectura de Computadoras del grupo.
- El memory manager propio se basa en el `malloc` de *The C Programming Language* (Kernighan y Ritchie, sección 8.7).
- Los tests `test_mm`, `test_proc`, `test_prio` y `test_sync` y sus utilidades los provee la cátedra. Se modificaron `test_prio` y `test_mm`:
  - `test_prio`: se completaron las constantes marcadas `TODO` con las prioridades del scheduler (0, 1 y 2), y se agregó `return 0;` al final — la función devuelve `uint64_t` y no tenía `return`, así que `-Wall` daba el warning `control reaches end of non-void function`.
  - `test_mm`: se agregó, antes del loop infinito, una validación del parámetro contra la memoria libre (`getMemoryStatus`). Si se pide más de la disponible, avisa por qué y termina, en vez de reintentar mallocs fallidos en silencio para siempre. La cátedra lo marcó en la clase de consulta. El resto del archivo no cambió.
- `test_sync` se dejó como lo provee la cátedra: toma 2 parámetros (incrementos y si usa semáforos) y siempre crea 2 pares de procesos, aunque la consigna menciona 3 parámetros. La cátedra confirmó por mail que se puede dejar así, siempre que `help` indique bien los parámetros.
- Las funciones de `tests/syscall.c` que la cátedra dejó como stubs se reemplazaron por llamadas a nuestras syscalls.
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
