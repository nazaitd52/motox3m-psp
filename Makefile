TARGET = RoadDash
OBJS = src/main.o

INCDIR =
CFLAGS = -O2 -G0 -Wall -Wextra
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)

LIBS = -lpspdebug -lpspdisplay -lpspctrl -lpspkernel

PSP_EBOOT_TITLE = Road Dash PSP
PSP_EBOOT_ICON = NULL

# Resolve the SDK location from the installed PSP toolchain.
PSPSDK := $(shell psp-config --pspsdk-path)

include $(PSPSDK)/lib/build.mak
