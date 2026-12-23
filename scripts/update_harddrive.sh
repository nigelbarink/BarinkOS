#!/bin/bash
# Update the kernel on the FAT16 partition of disk.img using mtools (no root needed)

OFFSET=$((2048 * 512))

mcopy -i disk.img@@$OFFSET build/kernel/myos.bin ::/boot/myos.bin -o
mcopy -i disk.img@@$OFFSET kernel/grub.cfg ::/boot/grub/grub.cfg -o

echo "Kernel updated on disk.img"
