# ZoneOS 0.1 "Aurora"

A bootable hobby x86 operating system: Multiboot kernel, bitmap PMM,
PSE paging + PAT write-combined framebuffer, heap, PS/2 keyboard/mouse,
RTC, PCI, ATA PIO, RTL8139 networking (Ethernet/ARP/IPv4/ICMP), and a
macOS-style damage-driven compositor with Liquid Glass translucency.

## Preview
[Screencast_20261204_020533.webm](https://github.com/user-attachments/assets/8b946adc-cc12-4675-9ec3-a1097a1e219e)

## Build & run
    ./build.sh run

Requires: i686-elf-gcc cross toolchain, nasm, grub-mkrescue + xorriso,
qemu-system-i386. Acceleration auto-detected (kvm/hvf/tcg).

## Try in the Terminal
    help        mem        uptime     lspci      ifconfig
    arp         ping 10.0.2.15       ping 10.0.2.2
    disk        glass off  hue 140    win        reboot

## Honest scope
Single-core, event-driven kernel. No userspace, no filesystem, no TCP,
no USB, no UEFI. Hobby-grade, not production.

## AI
This OS is also vibe-coded. but the code was tested first before it reached GitHub.
