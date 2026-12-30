EE_BIN = dkong.elf
EE_OBJS = src/main.o src/ps2_sdl_hooks.o

EE_CFLAGS += -O2 -Wall -Wno-unused-function
EE_INCS += -I$(PS2SDK)/ports/include/SDL2 -I$(PS2SDK)/ports/include -I$(GSKIT)/include -Isrc
EE_LDFLAGS += -L$(PS2SDK)/ports/lib -L$(GSKIT)/lib -L$(PS2SDK)/ee/lib

EE_LIBS = -Wl,--start-group \
	-lSDL2 \
	-lgskit -ldmakit -lpacket \
	-laudsrv \
	-lmtap -lpad \
	-lc -lkernel -lm \
	-Wl,--end-group

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

distclean:
	rm -f $(EE_BIN) $(EE_OBJS) src/chr_data.h

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
