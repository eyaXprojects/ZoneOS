#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"

CROSS=${CROSS:-i686-elf-}
CC="${CROSS}gcc"
NASM=nasm
CFLAGS="-std=gnu11 -O2 -Wall -Wextra -ffreestanding -fno-builtin \
 -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-pic -fno-pie \
 -fno-asynchronous-unwind-tables -mno-sse -mno-sse2 -mno-mmx -Ikernel"

command -v "$CC" >/dev/null || { echo "Need i686-elf-gcc cross toolchain"; exit 1; }
command -v "$NASM" >/dev/null || { echo "Need nasm"; exit 1; }

MKRESCUE=""
for c in grub-mkrescue i686-elf-grub-mkrescue grub2-mkrescue; do
  command -v "$c" >/dev/null && MKRESCUE="$c" && break
done
[ -n "$MKRESCUE" ] || { echo "Need grub-mkrescue + xorriso"; exit 1; }

mkdir -p build isodir/boot/grub
$NASM -f elf32 boot/boot.asm -o build/boot.o
$NASM -f elf32 boot/isr.asm  -o build/isr.o
OBJS="build/boot.o build/isr.o"
for f in core drivers net gfx ui main; do
  $CC $CFLAGS -c kernel/$f.c -o build/$f.o
  OBJS="$OBJS build/$f.o"
done
$CC -T boot/linker.ld -nostdlib -ffreestanding -o build/zoneos.bin $OBJS -lgcc

cp build/zoneos.bin isodir/boot/
cp boot/grub.cfg isodir/boot/grub/
$MKRESCUE -o zoneos.iso isodir >/dev/null 2>&1
echo "Built zoneos.iso"

if [ ! -f disk.img ]; then
  dd if=/dev/zero of=disk.img bs=1M count=8 2>/dev/null
  printf 'ZoneOS ATA test disk - hello from sector 0!' | dd of=disk.img conv=notrunc 2>/dev/null
fi

if [ "$1" = "run" ]; then
  command -v qemu-system-i386 >/dev/null || { echo "Need qemu-system-i386"; exit 1; }
  ACCEL=tcg
  [ "$(uname)" = "Linux" ] && [ -w /dev/kvm ] && ACCEL=kvm
  [ "$(uname)" = "Darwin" ] && ACCEL=hvf
  qemu-system-i386 -m 1G -enable-kvm -cpu max -boot d -cdrom zoneos.iso \
    -device rtl8139,netdev=n0 -netdev user,id=n0 \
    -drive file=disk.img,format=raw,if=ide \
    -serial stdio -vga std
fi
