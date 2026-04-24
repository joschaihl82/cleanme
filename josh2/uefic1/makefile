# Makefile (clang -> COFF object, lld-link -> PE/COFF EFI app)
# Erwartet: clang, lld-link (Teil von lld), llvm-objcopy (optional), qemu-system-x86_64, OVMF files
# Usage:
#   make		 # build bootx64.efi and copy to EFI/BOOT/BOOTX64.EFI
#   make run	 # run in QEMU+OVMF
#   make clean

SHELL := /bin/bash

# Tools (anpassbar)
CC		:= clang
LLD_LINK  := lld-link
OBJCOPY   := llvm-objcopy
QEMU	  := qemu-system-x86_64

# Fallback: falls llvm-objcopy nicht vorhanden, benutze objcopy
ifeq (, $(shell command -v $(OBJCOPY) 2>/dev/null))
  OBJCOPY := objcopy
endif

# Compiler flags: erzeugt COFF-Objekt für Windows target
CFLAGS := -target x86_64-pc-windows-gnu \
		  -O2 -fno-stack-protector -fshort-wchar \
		  -ffreestanding -fno-builtin -fno-exceptions -fno-rtti \
		  -Wall -Wextra -c

# Linker flags für lld-link (MS-style)
# /ENTRY:efi_main -> Entry symbol
# /SUBSYSTEM:EFI_APPLICATION -> PE subsystem for UEFI app
# /DLL optional; lld-link akzeptiert /DLL to mark as DLL-like; not strictly required
LINKFLAGS := /ENTRY:efi_main /SUBSYSTEM:EFI_APPLICATION /DLL

# Files
SRC := bootx64.c
OBJ := bootx64.o
EFI := bootx64.efi

# OVMF firmware files (anpassen falls nötig)
OVMF_CODE ?= OVMF_CODE_4M.fd
OVMF_VARS ?= OVMF_VARS_4M.fd

QEMU_OPTS ?= -m 1024

.PHONY: all run clean check_tools

all: check_tools $(EFI) copy_to_fat

# compile to COFF object
$(OBJ): $(SRC)
	@echo "Compiling $(SRC) -> $(OBJ) (COFF object for Windows target)"
	$(CC) $(CFLAGS) $(SRC) -o $(OBJ)

# link with lld-link to produce PE/COFF EFI app
$(EFI): $(OBJ)
	@echo "Linking $(OBJ) -> $(EFI) with $(LLD_LINK)"
	$(LLD_LINK) $(LINKFLAGS) $(OBJ) /OUT:$(EFI)
	@echo "Linked: $(EFI)"
	
# copy to FAT layout for OVMF
copy_to_fat: $(EFI)
	@mkdir -p EFI/BOOT
	@cp -f $(EFI) EFI/BOOT/BOOTX64.EFI
	@echo "Copied $(EFI) -> EFI/BOOT/BOOTX64.EFI"

# run in QEMU+OVMF
run: all
	@if [ ! -f "$(OVMF_CODE)" ]; then echo "OVMF_CODE not found: $(OVMF_CODE)"; exit 1; fi
	@if [ ! -f "$(OVMF_VARS)" ]; then echo "OVMF_VARS not found: $(OVMF_VARS)"; exit 1; fi
	@if ! command -v $(QEMU) >/dev/null 2>&1; then echo "qemu-system-x86_64 not found"; exit 1; fi
	$(QEMU) $(QEMU_OPTS) \
	  -drive if=pflash,format=raw,readonly,file=$(OVMF_CODE) \
	  -drive if=pflash,format=raw,file=$(OVMF_VARS) \
	  -drive file=fat:rw:$(PWD),format=raw

clean:
	-rm -f $(OBJ) $(EFI)
	-rm -rf EFI
	@echo "cleaned"

# check required tools
check_tools:
	@command -v $(CC) >/dev/null 2>&1 || { echo "clang not found. Install clang."; exit 1; }
	@command -v $(LLD_LINK) >/dev/null 2>&1 || { echo "lld-link not found. Install lld (ensure lld-link is in PATH)."; exit 1; }
	@command -v $(QEMU) >/dev/null 2>&1 || echo "qemu-system-x86_64 not found (only required for 'make run')"

