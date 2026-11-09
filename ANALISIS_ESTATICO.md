# Análisis estático con PVS-Studio

## Resultado

**No hay errores reales.** PVS-Studio reporta 12 avisos:

- **5 son falsos positivos** en código propio. Están justificados abajo.
- **7 están en los tests de la cátedra.**

| Dato | Valor |
| --- | --- |
| Versión | PVS-Studio 8.01 (Linux) |
| Analizadores | General Analysis, Optimization y 64-bit; niveles 1, 2 y 3 |
| Commit analizado | `d496155` (9 de noviembre de 2026) |
| Alcance | 69 archivos: 42 del kernel (`Kernel/`), incluidos los dos memory managers, y 27 de userland (`Userland/`), compilados como en la entrega |
| Fuera del alcance | `Toolchain/` y `Bootloader/` (base x64BareBones de la cátedra), y los tests unitarios de `Kernel/tests/` |

## Cómo se corrió

Con `pvs-studio-analyzer analyze` y `plog-converter`, dentro de la imagen de la cátedra en `amd64`.

## Falsos positivos en código propio

| Aviso | Dónde | Por qué no es un problema |
| --- | --- | --- |
| **V1044**: la condición del ciclo no depende de las iteraciones | `waitWithInterruptsDisabled`, en `Kernel/C/process/processManager.c` | El ciclo `while (child->state != ZOMBIE)` bloquea al padre y fuerza un cambio de contexto. El estado del hijo lo cambia otro proceso (el hijo al terminar, o quien lo mata) mientras el padre duerme, y eso el analizador no lo ve. El ciclo vuelve a chequear porque el padre se puede despertar antes de tiempo (por ejemplo, con `unblock`). |
| **V566**: constante entera convertida a puntero (×3) | `sampleCodeModuleAddress`, `kernelHeapStartAddress` y `totalRamMiBAddress`, en `Kernel/kernel.c` | Son direcciones físicas fijas del layout de x64BareBones. En `0x400000` se carga el módulo de userland, en `0x600000` empieza el heap y en `0x5020` el bootloader (Pure64) deja el tamaño de la RAM en MiB. No hay paginación, así que la dirección física es la del puntero |
| **V776**: ciclo potencialmente infinito | `mvarWriter`, en `Userland/SampleCodeModule/programs/mvarParticipants.c` | Es intencional. La consigna pide que los escritores de `mvar` escriban sin parar hasta que se los mate (ver la tabla de `mvar` en la consigna) |

## Avisos en los tests de la cátedra

| Aviso | Dónde | Por qué no es un problema |
| --- | --- | --- |
| **V576**: formato incorrecto en `printf` (×7) | `test_prio.c` (5), `test_sync.c` (1) y `test_util.c` (1) | Usan `%d` con argumentos de 64 bits (`int64_t` / `uint64_t`). Es código provisto que no se edita. Funciona igual: en la ABI x86-64 cada argumento variádico entero ocupa un slot de 64 bits, y el `printf` de userland (`libc/formatter.c`) lee los 32 bits bajos. Los valores que se imprimen (PIDs, prioridades de 0 a 2 y el valor final de `test_sync`) entran en un `int`. El de `test_util.c` está en `endless_loop_print`, que nunca se llama |
