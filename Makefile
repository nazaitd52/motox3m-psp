TARGET = MotoX3M
OBJS = src/main.o

INCDIR =
CFLAGS = -O2 -G0 -Wall -Wextra
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)

LIBS = -lm -lpspgu -lpspge -lpspdisplay -lpspctrl -lpspkernel

PSP_EBOOT_TITLE = Moto X3M PSP
PSP_EBOOT_ICON = NULL

include $(PSPSDK)/lib/build.mak
