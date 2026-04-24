TEMPLATE = aux
CONFIG += console

# --- PATHS (ADJUST THESE!) ----------------------------------------------------
# Path to OVMF firmware copied from Debian
EFI_CODE = /usr/share/ovmf/OVMF_CODE.fd
EFI_VARS = /usr/share/ovmf/OVMF_VARS.fd

# Paths to QEMU (Windows install)
QEMU = qemu-system-x86_64

# Output files
BUILD_DIR = $$PWD/build
EFI_APP = bootx64.efi
DISK_IMG = $$BUILD_DIR/efidisk.img
EFI_DIR = $$BUILD_DIR/EFI/BOOT

# --- MINGW-w64 COMPILERS -------------------------------------------------------
CC = gcc
LD = ld

# --- BUILD EFI APPLICATION -----------------------------------------------------
build.commands = \
    mkdir -p $$BUILD_DIR && \
    $(CC) -ffreestanding -fno-builtin -Os -c bootx64.c -o $$BUILD_DIR/bootx64.o && \
    $(LD) -e efi_main --subsystem=10 -o $$BUILD_DIR/$$EFI_APP $$BUILD_DIR/bootx64.o

QMAKE_EXTRA_TARGETS += build

# --- CREATE FAT EFI SYSTEM PARTITION IMAGE ------------------------------------
# We use Windows "fat32format" or "mkfs.fat" if installed (from MSYS or Rufus tools)
image.commands = \
    mkdir -p $$EFI_DIR && \
    cp $$BUILD_DIR/$$EFI_APP $$EFI_DIR/BOOTX64.EFI && \
    dd if=/dev/zero of=$$DISK_IMG bs=1M count=64 && \
    mkfs.fat $$DISK_IMG && \
    mmd -i $$DISK_IMG ::/EFI && \
    mmd -i $$DISK_IMG ::/EFI/BOOT && \
    mcopy -i $$DISK_IMG $$EFI_DIR/BOOTX64.EFI ::/EFI/BOOT/

image.depends = build
QMAKE_EXTRA_TARGETS += image

# --- RUN QEMU ON WINDOWS WITH OVMF --------------------------------------------
run.commands = \
    "\"$$QEMU\"" -machine q35 -m 256 \
        -drive if=pflash,format=raw,readonly=on,file="$$EFI_CODE" \
        -drive if=pflash,format=raw,file="$$EFI_VARS" \
        -drive format=raw,file="$$DISK_IMG",if=virtio

run.depends = image
QMAKE_EXTRA_TARGETS += run

