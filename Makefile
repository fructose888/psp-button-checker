TARGET = psp-button-checker
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -Wextra $(EXTRA_CFLAGS)
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)
BUILD_PRX = 1
ENCRYPT = 1
PSP_FW_VERSION = 660
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSP Button Checker
PSP_EBOOT_ICON = icon.png
LIBS = -lpspaudio
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
