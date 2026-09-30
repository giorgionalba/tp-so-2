# x64BareBones OS

Sistema operativo bare-metal para arquitectura Intel x86-64, desarrollado como trabajo práctico de Arquitectura de Computadores (ITBA). Corre sobre QEMU con gráficos VBE, teclado PS/2, sonido por PC speaker y una shell interactiva con juego Pac-Man integrado.

---

## Requisitos

- [Docker](https://docs.docker.com/get-docker/) — entorno de compilación
- [QEMU](https://www.qemu.org/download/) — emulador (`qemu-system-x86_64`)

En macOS:
```bash
brew install qemu
```

---

## Compilar y ejecutar

### Compilar

```bash
./compile.sh
```

Levanta el contenedor Docker `TP5` y compila el Toolchain y el Kernel dentro de él. El resultado es la imagen `Image/x64BareBonesImage.qcow2`.

> **Primera vez** — el contenedor debe existir previamente:
> ```bash
> docker build -t tpe-arqui .
> docker run --name TP5 -v "$(pwd)":/root -it tpe-arqui bash
> ```

### Ejecutar

```bash
./run.sh
```

Lanza QEMU con 512 MB de RAM y audio habilitado. Detecta automáticamente el SO host:

| Host  | Backend de audio |
|-------|-----------------|
| Linux | PulseAudio (`pa`) |
| macOS | CoreAudio (`coreaudio`) |

### Modo debug (GDB)

```bash
./run.sh -d
```

Arranca QEMU en modo espera (`-s -S`) en el puerto 1234:

```bash
gdb
(gdb) target remote :1234
```

---

## Arquitectura del proyecto

```
.
├── Bootloader/
│   ├── Pure64/          # Bootloader de 64 bits
│   └── BMFS/            # Sistema de archivos BareMetal
├── Kernel/
│   ├── kernel.c         # Punto de entrada del kernel
│   ├── loader.asm       # Setup inicial en ASM
│   ├── kernel.ld        # Linker script
│   ├── asm/             # IDT, IRQ stubs, teclado, sonido, RTC
│   └── C/
│       ├── drivers/     # Video (VBE), teclado, sonido, RTC
│       ├── include/     # Headers del kernel
│       └── syscallDispatcher.c / idtLoader.c / exceptions.c / ...
├── Userland/
│   └── SampleCodeModule/C/
│       ├── shell.c           # Shell interactiva
│       ├── shellUtils.c      # Comandos y utilidades
│       ├── pacman/           # Juego Pac-Man completo
│       ├── music.c           # Música por PC speaker
│       └── std_lib.c         # Biblioteca estándar de usuario
├── Toolchain/
│   └── ModulePacker/    # Empaqueta módulos en la imagen de disco
├── Image/               # Imagen de disco generada
├── Dockerfile
├── compile.sh
└── run.sh
```

---

## Shell

Al iniciar el sistema se presenta una shell interactiva con prompt `$`.

| Comando | Descripción |
|---------|-------------|
| `help` | Lista todos los comandos disponibles |
| `clear` | Limpia la pantalla |
| `echo <texto>` | Imprime un mensaje en pantalla |
| `time` | Muestra la hora actual (RTC) |
| `inforeg` | Muestra los registros guardados al presionar ESC |
| `fontsize [1-4]` | Consulta o cambia el tamaño de fuente |
| `testdiv` | Dispara una excepción de división por cero |
| `testop` | Dispara una excepción de opcode inválido |
| `diagnostics` | Mide FPS, velocidad de CPU y tiempo de acceso a hardware |
| `sethash <hex>` | Almacena un hash de 64 bits en el kernel |
| `gethash` | Muestra el hash almacenado |
| `crack` | Crackea por fuerza bruta una clave de hasta 5 letras minúsculas |
| `pacman` | Lanza el juego Pac-Man |

**Teclas especiales:**
- **ESC** — guarda un snapshot de todos los registros de la CPU (luego consultables con `inforeg`)
- **Backspace** — borra el último carácter ingresado

---

## Pac-Man

Juego completo con gráficos pixel-art sobre framebuffer VBE y música sincronizada por PC speaker.

### Modos de juego

| Tecla | Modo |
|-------|------|
| `1` | 1 jugador vs. IA |
| `2` | 2 jugadores |

### Dificultad

Seleccionable desde el menú: `E` Easy · `M` Medium · `H` Hard

### Controles en juego

| Teclas | Acción |
|--------|--------|
| `W A S D` | Mover a Pac-Man |
| `I J K L` | Mover al segundo jugador (modo 2P) |
| `Backspace` / `ESC` | Volver al menú |
| `Q` | Salir al shell |
| `R` / `Enter` | Reiniciar (pantalla de fin de partida) |

### Características

- Fantasmas con IA que persiguen a Pac-Man
- Modo frightened (fantasmas azules) al comer power-pellets
- Cereza bonus y high score persistente en sesión
- Música reproducida por PC speaker con frecuencias reales
- Menú gráfico responsivo adaptable a distintas resoluciones de pantalla

---

## Syscalls

Interfaz kernel-usuario vía interrupción de software (`int 0x80`):

| N° | Nombre | Descripción |
|----|--------|-------------|
| 0 | `SYS_READ` | Leer caracteres de teclado (stdin) |
| 1 | `SYS_WRITE` | Escribir en pantalla (stdout/stderr) |
| 2 | `SYS_CLEAR` | Limpiar framebuffer |
| 3 | `SYS_TIME` | Obtener hora del RTC |
| 4 | `SYS_REGISTERS` | Obtener snapshot de registros (ESC) |
| 5 | `SYS_TICKS` | Obtener ticks del timer (18 Hz) |
| 6 | `SYS_SCREEN_INFO` | Obtener resolución de pantalla |
| 7 | `SYS_DRAW_RECT` | Dibujar rectángulo en pantalla |
| 8 | `SYS_GET_FONT_SIZE` | Obtener tamaño de fuente actual |
| 9 | `SYS_SET_FONT_SIZE` | Cambiar tamaño de fuente (1–4) |
| 10 | `SYS_SET_HASH` | Almacenar hash en el kernel |
| 11 | `SYS_GET_HASH` | Leer hash almacenado |
| 12 | `SYS_PEEK_KEY` | Leer tecla sin bloquear |
| 13 | `SYS_SOUND` | Reproducir frecuencia por PC speaker |
| 14 | `SYS_SET_FONT_COLOR` | Cambiar color de fuente (RGB) |

---

## Autores

- **Giorgio Nalbandian**
- **Santino Ravano**
- **Maria Rosario Assad**

Trabajo Práctico Especial — Arquitectura de Computadores  
Instituto Tecnológico de Buenos Aires (ITBA)

---

*Basado en el framework x64BareBones de Rodrigo Rearden (RowDaBoat) y Augusto Nizzo McIntosh.*
