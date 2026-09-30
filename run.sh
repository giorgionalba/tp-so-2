#!/bin/bash

if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    if [ "$1" = "-d" ]; then
        qemu-system-x86_64 -s -S \
            -hda Image/x64BareBonesImage.qcow2 \
            -m 512 \
            -audiodev pa,id=speaker \
            -machine pcspk-audiodev=speaker
    else
        qemu-system-x86_64 \
            -hda Image/x64BareBonesImage.qcow2 \
            -m 512 \
            -audiodev pa,id=speaker \
            -machine pcspk-audiodev=speaker
    fi
elif [[ "$OSTYPE" == "darwin"* ]]; then
    if [ "$1" = "-d" ]; then
        qemu-system-x86_64 -s -S \
            -hda Image/x64BareBonesImage.qcow2 \
            -m 512 \
            -audiodev coreaudio,id=speaker \
            -machine pcspk-audiodev=speaker
    else
        qemu-system-x86_64 \
            -hda Image/x64BareBonesImage.qcow2 \
            -m 512 \
            -audiodev coreaudio,id=speaker \
            -machine pcspk-audiodev=speaker
    fi
else
    echo "Sistema operativo no soportado"
    exit 1
fi
