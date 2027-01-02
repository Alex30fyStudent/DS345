# Builds ds5k.bin, ds5p.bin, ds4k.bin, ds4p.bin and ds5g.bin (raw, position independent LV2 kernel payloads)
# and nex.bin (PS2 emulator hooks, linked at 0x2D0000) with PSL1GHT.
# DS345 builds the configurable gesture overlay in its own payload, 2026-12-30.
# The touch payload also builds with the Debian/Ubuntu cross compiler, no PS3 tools:
#   make touch PREFIX=powerpc64-linux-gnu- EXTRA_CFLAGS="-mabi=elfv1 -fno-pic -no-pie"
PREFIX ?= $(PS3DEV)/ppu/bin/ppu-
CC := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
OBJDUMP := $(PREFIX)objdump
CFLAGS := -O2 -fno-unroll-loops -fno-peel-loops -fno-tree-vectorize -fno-align-functions -fno-align-loops -fno-align-jumps -fno-align-labels -mcpu=cell -m64 -ffreestanding -fno-builtin -nostdlib -fno-jump-tables -fno-tree-loop-distribute-patterns \
          -fno-asynchronous-unwind-tables -fno-stack-protector -mtraceback=no -Wall -Wextra -Werror $(EXTRA_CFLAGS)

all: ds5k.bin ds5p.bin ds4k.bin ds4p.bin ds5g.bin nex.bin check

ds5k.elf: start.S ds5k.c ds5k.h kcommon.h ../gesture.h ../map.h ../response.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ start.S ds5k.c

ds5p.elf: pstart.S ds5p.c ds5k.h kcommon.h ../gesture.h ../map.h ../response.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ pstart.S ds5p.c

ds4k.elf: ds4start.S ds4k.c ds5k.h kcommon.h ../gesture.h ../map.h ../response.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ ds4start.S ds4k.c

ds4p.elf: ds4pstart.S ds4p.c ds5k.h kcommon.h ../gesture.h ../map.h ../response.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ ds4pstart.S ds4p.c

ds5g.elf: touchstart.S ds5g.c ds5k.h kcommon.h ../gesture.h ../map.h ../response.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ touchstart.S ds5g.c

nex.elf: nexstart.S nex.c nex.ld
	$(CC) $(CFLAGS) -T nex.ld -Wl,--no-dynamic-linker -o $@ nexstart.S nex.c

# linked into the PS2 emulator by ps2_netemu/netemu_patch.py (raw code at 0x2D0000)
nex.bin: nex.elf
	$(OBJCOPY) -O binary -j .text $< $@

ds5k.bin: ds5k.elf mkpad.py
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5K_CTX_OFF

ds4k.bin: ds4k.elf mkpad.py
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS4K_CTX_OFF

ds4p.bin: ds4p.elf mkpad.py ds4_bt_record.bin
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS4P_TPL_OFF DS4P_TPL_OFF ds4_bt_record.bin

ds5p.bin: ds5p.elf mkpad.py ds5_bt_record.bin
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5P_TPL_OFF DS5P_TPL_OFF ds5_bt_record.bin

ds5g.bin: ds5g.elf mkpad.py
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5G_CTX_OFF

# Refuse a payload that touches its own TOC/.rodata/.data (r2 is the kernel TOC at runtime).
CHECK_ELFS ?= ds5k.elf ds5p.elf ds4k.elf ds4p.elf ds5g.elf nex.elf
check: $(CHECK_ELFS)
	@for e in $^; do $(OBJDUMP) -h $$e | awk '$$2 ~ /^\.(rodata|toc|got|data|bss)$$/ && $$3 !~ /^0+$$/ {print "non-empty section " $$2; bad=1} END {exit bad}' || exit 1; \
	  ! $(OBJDUMP) -d $$e | grep -E '\(r2\)' | grep -v '80 02 00 00' || { echo "$$e uses r2 (TOC)"; exit 1; }; done
	@echo "payload check OK"

touch:
	$(MAKE) ds5g.bin check CHECK_ELFS=ds5g.elf

# ds5k and ds4k that take the lightbar colour from ds5g. Used only when a
# lightbar mode is chosen; the plain builds stay byte for byte upstream's.
light: ds5kl.bin ds4kl.bin
	$(MAKE) check CHECK_ELFS="ds5kl.elf ds4kl.elf"

ds5kl.elf: start.S ds5k.c ds5k.h kcommon.h ../response.h payload.ld
	$(CC) $(CFLAGS) -DDS345_LIGHT -T payload.ld -Wl,--no-dynamic-linker -o $@ start.S ds5k.c

ds4kl.elf: ds4start.S ds4k.c ds5k.h kcommon.h ../response.h payload.ld
	$(CC) $(CFLAGS) -DDS345_LIGHT -T payload.ld -Wl,--no-dynamic-linker -o $@ ds4start.S ds4k.c

ds5kl.bin: ds5kl.elf mkpad.py
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5K_CTX_OFF

ds4kl.bin: ds4kl.elf mkpad.py
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS4K_CTX_OFF

.PHONY: all check touch light clean

clean:
	rm -f ds5kl.elf ds5kl.bin ds5kl.bin.code ds4kl.elf ds4kl.bin ds4kl.bin.code nex.elf nex.bin ds4k.elf ds4k.bin ds4k.bin.code ds4p.elf ds4p.bin ds4p.bin.code ds5g.elf ds5g.bin ds5g.bin.code ds5k.elf ds5k.bin ds5k.bin.code ds5p.elf ds5p.bin ds5p.bin.code
