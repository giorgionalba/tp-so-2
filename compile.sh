#!/bin/bash
# Compila dentro del contenedor tp2-so, creado con la imagen de la cátedra.
# Uso:
#   ./compile.sh          compila todo (make all)
#   ./compile.sh <regla>  ejecuta esa regla del Makefile raíz (test, clean, buddy, ...)
#   ./compile.sh shell    abre una terminal dentro del contenedor

IMAGE="agodio/itba-so-multiarch:3.1"
CONTAINER="tp2-so"

if ! docker container inspect "$CONTAINER" >/dev/null 2>&1; then
    docker run -d --name "$CONTAINER" -v "$(pwd)":/root -w /root "$IMAGE" sleep infinity >/dev/null || exit 1
fi
docker start "$CONTAINER" >/dev/null

if [[ "$1" = "shell" ]]; then
    exec docker exec -it "$CONTAINER" bash
fi

# El Toolchain se compila dentro del contenedor para que mp.bin coincida con su arquitectura.
docker exec "$CONTAINER" make -C Toolchain || exit 1
docker exec "$CONTAINER" make "${1:-all}"
