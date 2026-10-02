#!/bin/bash
# Uso:
#   ./run.sh        ejecuta el kernel
#   ./run.sh gdb    congela el CPU y espera a gdb en el puerto 1234 (también acepta -d)
#   ./run.sh int    imprime las interrupciones que ocurren (qemu -d int)

if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    AUDIO="pa"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    AUDIO="coreaudio"
else
    echo "Sistema operativo no soportado"
    exit 1
fi

QEMU_ARGS=(-hda Image/x64BareBonesImage.qcow2 -m 512 -audiodev "$AUDIO",id=speaker -machine pcspk-audiodev=speaker)

if [[ "$1" = "gdb" || "$1" = "-d" ]]; then
    qemu-system-x86_64 -s -S "${QEMU_ARGS[@]}"
elif [[ "$1" = "int" ]]; then
    qemu-system-x86_64 "${QEMU_ARGS[@]}" -d int 2>&1 | grep "v="
else
    qemu-system-x86_64 "${QEMU_ARGS[@]}"
fi
