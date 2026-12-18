DEVKITPRO ?= /opt/devkitpro
DEVKITPPC ?= $(DEVKITPRO)/devkitPPC
ifeq ($(wildcard $(DEVKITPPC)/wii_rules),)
$(error devkitPPC absent : installer devkitPPC et libogc avec devkitPro)
endif
include $(DEVKITPPC)/wii_rules
CC := $(DEVKITPPC)/bin/powerpc-eabi-gcc
CFLAGS := -O2 -Wall -Wextra -std=gnu11 $(MACHDEP) -I$(DEVKITPRO)/libogc/include -I$(DEVKITPRO)/portlibs/wii/include -I$(DEVKITPRO)/portlibs/ppc/include
LDFLAGS := $(MACHDEP) -L$(DEVKITPRO)/portlibs/wii/lib -L$(DEVKITPRO)/portlibs/ppc/lib -L$(DEVKITPRO)/libogc/lib/wii
LIBS := -lgrrlib -lpngu $(shell $(PORTLIBS_PATH)/wii/bin/powerpc-eabi-pkg-config freetype2 libpng libjpeg --libs) -lfat -lwiiuse -lbte -logc -lm
.PHONY: all clean
all: apps/hn-sound/boot.dol
build:
	mkdir -p build
build/main.o: source/main.c source/model.h source/link.h source/link_protocol.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/model.o: source/model.c source/model.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/assets.o: source/assets.S assets/Nunito.ttf | build
	$(CC) $(CFLAGS) -c $< -o $@
build/link.o: source/link.c source/link.h source/link_protocol.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/link_protocol.o: source/link_protocol.c source/link_protocol.h source/model.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/hn-sound.elf: build/main.o build/model.o build/assets.o build/link.o build/link_protocol.o
	$(CC) $^ $(LDFLAGS) $(LIBS) -o $@
apps/hn-sound/boot.dol: build/hn-sound.elf
	$(DEVKITPRO)/tools/bin/elf2dol $< $@
clean:
	rm -rf build apps/hn-sound/boot.dol
