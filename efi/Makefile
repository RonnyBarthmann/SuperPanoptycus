# SuperPanoptycus als UEFI-Anwendung (bare metal, kein Betriebssystem) + bootfaehiges ISO.
#   make            -> build/superpanoptycus-efi.iso   (CD/DVD, qemu/OVMF, Ventoy; per dd auch auf USB-Stick)
#   make run        -> ISO in qemu-system-x86_64 mit OVMF starten
#   make clean
# Benoetigt: clang, lld (lld-link), python3, xorriso, mtools, dosfstools (mkfs.fat); fuer "run": qemu + ovmf.

CLANG   ?= clang
LLD     ?= lld-link
PYTHON  ?= python3
XORRISO ?= xorriso
RES     := $(shell $(CLANG) -print-resource-dir)
ROOT    := ..
B       := build
OVMF_CODE ?= $(firstword $(wildcard /usr/share/OVMF/OVMF_CODE_4M.fd /usr/share/OVMF/OVMF_CODE.fd /usr/share/edk2/ovmf/OVMF_CODE.fd /usr/share/qemu/OVMF.fd))
OVMF_VARS ?= $(firstword $(wildcard /usr/share/OVMF/OVMF_VARS_4M.fd /usr/share/OVMF/OVMF_VARS.fd /usr/share/edk2/ovmf/OVMF_VARS.fd))

# Windows-Triple (PE/COFF + MS-x64-ABI = UEFI-ABI), aber ohne die Windows-Makros: der Spielcode soll den "Unix"-Zweig nehmen.
CFLAGS  := --target=x86_64-unknown-windows-gnu -std=gnu11 -O2 -ffreestanding -fno-stack-protector -mno-stack-arg-probe \
           -mno-red-zone -fshort-wchar -fno-math-errno -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-pic -fno-pie \
           -fno-delete-null-pointer-checks -fno-strict-aliasing \
           -U_WIN32 -U_WIN64 -U__WIN32 -U__WIN32__ -U__WIN64 -U__WIN64__ -U__MINGW32__ -U__MINGW64__ -U__MSVCRT__ \
           -DSUPERPANOPTYCUS_UEFI $(if $(DEBUG),-DEFI_DEBUG) -D_POSIX_C_SOURCE=200809L -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
           -nostdinc -isystem include -isystem $(RES)/include -I. -I$(ROOT)
LDFLAGS := /subsystem:efi_application /entry:efi_main /nodefaultlib /opt:ref /filealign:512 /base:0x100000 /fixed:no /dynamicbase

GAME    := main config items raster mapgen pngout export game sdl_wrapper_sw
PLAT    := efi_start efi_mem efi_libc efi_stdio efi_threads efi_gfx efi_input sdl_wrapper_efi
OBJS    := $(addprefix $(B)/game_,$(GAME:=.o)) $(addprefix $(B)/plat_,$(PLAT:=.o)) $(B)/embedded.o
# Launcher (BOOTX64.EFI): eigenes Programm mit kleiner Speicher-Arena; startet das Spiel (GAME.EFI) als Kindprogramm
LGAME   := config items raster pngout sdl_wrapper_sw
LOBJS   := $(B)/launcher_main.o $(addprefix $(B)/game_,$(LGAME:=.o)) $(addprefix $(B)/lplat_,$(PLAT:=.o)) $(B)/embedded.o
LFLAGS  := -DEFI_ARENA_MAX_MB=256

all: $(B)/superpanoptycus-efi.iso

$(B)/launcher_main.o: $(ROOT)/launcher.c $(wildcard $(ROOT)/*.h $(ROOT)/*.c) | $(B)
	$(CLANG) $(CFLAGS) -c $< -o $@
$(B)/lplat_%.o: %.c $(wildcard *.h) | $(B)
	$(CLANG) $(CFLAGS) $(LFLAGS) -c $< -o $@

$(B)/game_sdl_wrapper_sw.o: $(ROOT)/sdl_wrapper_sw.c | $(B)
	$(CLANG) $(CFLAGS) -O3 -c $< -o $@
$(B)/game_%.o: $(ROOT)/%.c $(wildcard $(ROOT)/*.h $(ROOT)/*.c) | $(B)
	$(CLANG) $(CFLAGS) -c $< -o $@
$(B)/plat_%.o: %.c $(wildcard *.h) | $(B)
	$(CLANG) $(CFLAGS) -c $< -o $@

# Konfiguration fuer UEFI: Software-Renderer erzwingen
$(B)/superpanoptycus.conf: $(ROOT)/data/superpanoptycus.default.conf | $(B)
	sed -E 's/^force_software[[:space:]]*=.*/force_software = 1/' $< > $@
	grep -q '^force_software = 1' $@

DATAFILES := $(filter-out $(ROOT)/data/superpanoptycus.default.conf,$(wildcard $(ROOT)/data/*.dat))
$(B)/embedded.c: tools/embed.py $(B)/superpanoptycus.conf $(DATAFILES) $(ROOT)/data/superpanoptycus.default.conf
	$(PYTHON) tools/embed.py $@ data/superpanoptycus.conf=$(B)/superpanoptycus.conf data/superpanoptycus.default.conf=$(ROOT)/data/superpanoptycus.default.conf \
	    $(foreach f,$(DATAFILES),data/$(notdir $(f))=$(f))
$(B)/embedded.o: $(B)/embedded.c
	$(CLANG) $(CFLAGS) -c $< -o $@

$(B)/GAME.EFI: $(OBJS)
	$(LLD) $(LDFLAGS) /out:$@ $(OBJS)

$(B)/BOOTX64.EFI: $(LOBJS)
	$(LLD) $(LDFLAGS) /out:$@ $(LOBJS)

# ESP-Image (FAT) fuer El Torito und als GPT-Partition (USB-Stick)
$(B)/efiboot.img: $(B)/BOOTX64.EFI $(B)/GAME.EFI
	rm -f $@ $@.tmp
	dd if=/dev/zero of=$@.tmp bs=1M count=$$(( ( ( $$(stat -c %s $(B)/BOOTX64.EFI) + $$(stat -c %s $(B)/GAME.EFI) ) / 1048576 ) + 6 )) status=none
	mkfs.fat -F 16 -s 1 -n SUPERPANOPT $@.tmp >/dev/null
	mmd -i $@.tmp ::/EFI ::/EFI/BOOT ::/EFI/superpanoptycus ::/superpanoptycus
	mcopy -i $@.tmp $(B)/BOOTX64.EFI ::/EFI/BOOT/BOOTX64.EFI
	mcopy -i $@.tmp $(B)/GAME.EFI ::/EFI/superpanoptycus/GAME.EFI
	mv $@.tmp $@

$(B)/superpanoptycus-efi.iso: $(B)/efiboot.img $(B)/BOOTX64.EFI $(B)/GAME.EFI
	rm -rf $(B)/iso && mkdir -p $(B)/iso/EFI/BOOT $(B)/iso/EFI/superpanoptycus $(B)/iso/superpanoptycus
	cp $(B)/BOOTX64.EFI $(B)/iso/EFI/BOOT/BOOTX64.EFI
	cp $(B)/GAME.EFI $(B)/iso/EFI/superpanoptycus/GAME.EFI
	printf 'Dieser Ordner kann auf einem beschreibbaren FAT-Datentraeger liegen, damit SuperPanoptycus dort Spielstand und Konfiguration speichert.\n' > $(B)/iso/superpanoptycus/LIESMICH.txt
	$(XORRISO) -as mkisofs -iso-level 3 -full-iso9660-filenames -joliet -joliet-long -rational-rock -volid SUPERPANOPTYCUS \
	    -o $@ -append_partition 2 0xef $(B)/efiboot.img -appended_part_as_gpt \
	    -e --interval:appended_partition_2:all:: -no-emul-boot -isohybrid-gpt-basdat $(B)/iso
	@ls -l $@

$(B):
	mkdir -p $(B)

run: $(B)/superpanoptycus-efi.iso
	cp -f $(OVMF_VARS) $(B)/OVMF_VARS.fd
	qemu-system-x86_64 -machine q35 -m 2G -smp 4 -cpu max \
	    -drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) -drive if=pflash,format=raw,file=$(B)/OVMF_VARS.fd \
	    -device VGA,xres=1920,yres=1080 -cdrom $< -boot d -usb -device usb-tablet

clean:
	rm -rf $(B)

.PHONY: all run clean
