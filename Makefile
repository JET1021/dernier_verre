ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM non defini : installe devkitPro (3ds-dev))
endif
include $(DEVKITARM)/3ds_rules

TARGET  := dernier-verre
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ -I$(CTRULIB)/include
LDFLAGS := -specs=3dsx.specs $(ARCH) -L$(CTRULIB)/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

all: $(TARGET).3dsx

$(TARGET).elf: source/main.c source/game.c source/game.h
	$(CC) $(CFLAGS) source/main.c source/game.c $(LDFLAGS) $(LIBS) -o $@

$(TARGET).3dsx: $(TARGET).elf $(wildcard gfx/*.png)
	smdhtool --create "Dernier Verre" "Duel de shots contre une demone" "JET" $(CTRULIB)/default_icon.png $(TARGET).smdh
	mkdir -p romfs
	@for f in perso perso_ivre; do if [ -f gfx/$$f.png ]; then tex3ds -f rgba8888 -o romfs/$$f.t3x gfx/$$f.png; fi; done
	3dsxtool $< $@ --smdh=$(TARGET).smdh --romfs=romfs

clean:
	rm -rf romfs
	rm -f $(TARGET).elf $(TARGET).3dsx $(TARGET).smdh
