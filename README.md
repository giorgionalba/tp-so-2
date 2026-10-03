# TP2 — Sistemas Operativos

Kernel monolítico de 64 bits con administración de memoria, procesos, scheduling, sincronización e IPC, construido sobre la base x64BareBones del TP de Arquitectura de Computadores (ITBA).

> Este README se completa a medida que avanza el trabajo. Las secciones marcadas como *pendiente* corresponden a lo que exige la consigna (`docs/TP_2.md`).

---

## Requisitos

- [Docker](https://docs.docker.com/get-docker/) — entorno de compilación
- [QEMU](https://www.qemu.org/download/) — emulador (`qemu-system-x86_64`)

```bash
docker pull agodio/itba-so-multiarch:3.1
brew install qemu        # macOS
```

La compilación debe hacerse con la imagen de la cátedra `agodio/itba-so-multiarch:3.1`.

---

## Compilar y ejecutar

```bash
./compile.sh          # compila todo (crea el contenedor tp2-so la primera vez)
./compile.sh test     # corre los tests unitarios
./compile.sh clean    # limpia
./compile.sh shell    # terminal dentro del contenedor
./run.sh              # ejecuta el kernel en QEMU
./run.sh gdb          # QEMU esperando a gdb en el puerto 1234
```

El resultado de la compilación es la imagen `Image/x64BareBonesImage.qcow2`.

---

## Estructura del proyecto

```
.
├── Bootloader/          # Pure64 (bootloader de 64 bits) y BMFS
├── Kernel/
│   ├── kernel.c         # Punto de entrada del kernel
│   ├── C/               # Drivers, interrupciones, syscalls, memory manager
│   ├── asm/             # IDT, IRQ y teclado en assembly
│   └── tests/           # Tests unitarios (CuTest)
├── Userland/
│   └── SampleCodeModule/
│       ├── C/           # Shell y biblioteca de usuario
│       └── tests/       # Tests provistos por la cátedra
├── Toolchain/           # ModulePacker: empaqueta kernel y userland
├── Image/               # Imagen de disco generada
├── compile.sh
└── run.sh
```

---

## Estado actual

Shell con prompt `$` y los comandos `help`, `clear` y `echo <texto>`.

Syscalls disponibles (vía `int 0x80`):

| N° | Nombre | Descripción |
|----|--------|-------------|
| 0 | `SYS_READ` | Leer del teclado (stdin) |
| 1 | `SYS_WRITE` | Escribir en pantalla (stdout/stderr) |
| 2 | `SYS_CLEAR` | Limpiar la pantalla |
| 5 | `SYS_TICKS` | Ticks del timer |
| 14 | `SYS_SET_FONT_COLOR` | Cambiar color de fuente (RGB) |

---

## Pendiente de documentar

- Decisiones de diseño
- Limitaciones
- Problemas encontrados y cómo se resolvieron
- Citas de código y uso de IA
- Instrucciones de replicación: comandos, tests y parámetros, caracteres especiales para pipes y background, atajos de teclado y ejemplos

---

## Autores

- Giorgio Nalbandian
- Santino Ravano
- Maria Rosario Assad

Instituto Tecnológico de Buenos Aires (ITBA).

*Basado en el framework x64BareBones de Rodrigo Rearden (RowDaBoat) y Augusto Nizzo McIntosh.*
