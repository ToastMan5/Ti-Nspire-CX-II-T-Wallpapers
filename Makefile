GCC := nspire-gcc
LD := nspire-ld
GENZEHN := genzehn
CFLAGS := -marm -mcpu=arm926ej-s -Os -Wall -Wextra -std=gnu11
all: wphome.tns
wphome.o: wphome.c
	$(GCC) $(CFLAGS) -c $< -o $@
wphome.elf: wphome.o
	$(LD) $< -o $@
wphome.tns: wphome.elf
	$(GENZEHN) --input $< --output $@ --name "wphome" --color-support 1 --touchpad-support 1 --clickpad-support 0 --240x320-support 1
clean:
	rm -f wphome.o wphome.elf wphome.tns
