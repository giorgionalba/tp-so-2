# Reglas de juego

TP2 de Sistemas Operativos (ITBA): kernel monolítico de 64 bits sobre la base x64BareBones.
La consigna completa está en [docs/TP_2.md](docs/TP_2.md) (también en `docs/TP_2.pdf`). Es la fuente de verdad: ante cualquier duda de alcance, se consulta ahí antes de decidir.

## Calidad de código

- Se respetan los principios SOLID aplicados a C:
  - **S**: cada módulo (`.c` + `.h`) tiene una única responsabilidad.
  - **O**: se extiende agregando implementaciones detrás de una interfaz, no modificando a los clientes.
  - **L**: toda implementación de una interfaz es intercambiable sin que el cliente lo note.
  - **I**: interfaces chicas y específicas; un header no expone lo que sus clientes no usan.
  - **D**: los módulos dependen de interfaces (headers con tipos opacos / punteros a función), no de implementaciones concretas.
- Ejemplo directo de la consigna: el memory manager propio y el buddy system comparten una misma interfaz y se elige uno en tiempo de compilación (`#ifdef`). El resto del kernel nunca debe saber cuál está activo.
- Funciones cortas, con un solo nivel de abstracción y nombres que expliquen la intención. Sin números mágicos: constantes con nombre.
- Estado global lo mínimo posible; lo que sea interno de un módulo va `static`. Tipos opacos (`typedef struct XCDT *XADT`) para ocultar la representación, como ya hace `memoryManager.h`.
- Sin código muerto, sin código comentado, sin duplicación. Se reutiliza o se extrae.
- **Sin comentarios en el código.** Los nombres de funciones, variables y constantes explican la intención; si algo necesita un comentario, se renombra o se extrae una función con un nombre que lo diga.
- Respetar el estilo del código que rodea al cambio (tabs, llaves, naming `camelCase`).

## Requisitos duros de la consigna

- Compilar con `-Wall` **sin warnings**. Un warning es un bug.
- Sin busy waiting, deadlocks, inanición ni race conditions (salvo `loop` y `test_sync` sin semáforos, que la consigna exime).
- Atomicidad con instrucciones que la garanticen (por ejemplo `xchg`) en semáforos.
- Los procesos hablan con el kernel **solo** por syscalls.
- Los tests `test_mm`, `test_proc` y `test_sync` deben pasar como procesos de usuario (no built-ins), en foreground y background.
- El repo es privado y **no versiona binarios** (imágenes `.img`/`.vmdk`, `.bin`, `build.log`, `.dSYM`, `*.out`). Se agregan al `.gitignore`; no se commitean.
- Compilación dentro de la imagen `agodio/itba-so-multiarch:3.1`. `make`, `make all` y `make <memory_manager>` son solo para compilar; cualquier otra tarea (correr qemu, docker, etc.) usa reglas propias.
- Análisis con PVS-Studio sin problemas; los falsos positivos se justifican.

## Tests

- **Toda funcionalidad nueva o modificada se entrega con sus tests unitarios.** No hay cambio de comportamiento sin test que lo cubra. Se escribe el test junto con el código (idealmente antes).
- Los tests unitarios viven en `Kernel/tests/` y usan CuTest con el patrón `given / when / then`, como `MemoryManagerTest.c`. Se compilan con el gcc nativo y se corren con `make test` desde `Kernel/tests`, sin qemu.
- Para que un módulo sea testeable en el host no debe depender del hardware. Si lo necesita, se inyecta detrás de una interfaz (memoria gestionada, reloj, etc.), igual que `createMemoryManager` recibe la memoria que administra.
- Cada test cubre un comportamiento, es independiente de los demás y no comparte estado mutable entre casos. Se cubren también los casos borde y de error: memoria agotada, `free` de puntero inválido, pipe sin lectores o sin escritores, semáforo inexistente, etc.
- **Los 4 tests que nombra la consigna no se editan, nunca**: `test_mm`, `test_proc` (`test_processes.c`), `test_prio` y `test_sync`, en `Userland/SampleCodeModule/tests/`. Si el código no los pasa, se cambia el código. Lo único editable de ellos es lo que la cátedra dejó para completar: las constantes marcadas `TODO` de `test_prio`. Los stubs de `syscall.c` se reemplazan por las syscalls reales.
- Todo lo demás se puede editar, incluidos los unitarios CuTest de `Kernel/tests/`: se adaptan cuando cambia una interfaz, avisando qué se cambió. Los `test_*` son pruebas de integración y no reemplazan a los unitarios.
- Antes de dar algo por terminado: `make test` en verde y compilación completa sin warnings. Se informa el resultado real, incluidos los fallos.

## Flujo de trabajo

- Un cambio, un objetivo. Cambios chicos y revisables; no se mezcla refactor con funcionalidad nueva.
- Commits: **una sola línea**, formato Conventional Commits (`feat:`, `fix:`, `refactor:`, `test:`, `chore:`, `docs:`) y descripción **en español**. Ejemplo: `feat: agregar buddy system con interfaz común`.
- No se commitea ni se pushea sin que se pida explícitamente.
- No se tocan archivos ajenos al objetivo del cambio.
