# Builds both screensavers with MinGW-w64 (32-bit, so they run on 32- and 64-bit Windows).
#
#   Linux (Debian/Ubuntu):   sudo apt install gcc-mingw-w64-i686   then   make
#   Windows (MSYS2, MINGW32 shell):   pacman -S make mingw-w64-i686-gcc   then   make CC=gcc WINDRES=windres
#
# Output goes to build/.  "make checksums" also writes build/SHA256SUMS.txt.

CC      = i686-w64-mingw32-gcc
WINDRES = i686-w64-mingw32-windres
CFLAGS  = -O2 -Wall -Wno-unused-function -mwindows -static -s
LIBS    = -lgdi32 -luser32 -ladvapi32 -lm
OUT     = build

all: $(OUT)/OpsConsole.scr $(OUT)/QTerm.scr

$(OUT):
	mkdir -p $(OUT)

$(OUT)/ops-res.o: ops-console/opsconsole.rc ops-console/resource.h ops-console/opsconsole.manifest | $(OUT)
	$(WINDRES) -I ops-console ops-console/opsconsole.rc -O coff -o $@

$(OUT)/OpsConsole.scr: $(wildcard ops-console/*.c ops-console/*.h) $(OUT)/ops-res.o
	$(CC) $(CFLAGS) -o $@ ops-console/opsconsole.c $(OUT)/ops-res.o $(LIBS)

$(OUT)/qterm-res.o: qterm/qterm.rc qterm/qresource.h qterm/qterm.manifest | $(OUT)
	$(WINDRES) -I qterm qterm/qterm.rc -O coff -o $@

$(OUT)/QTerm.scr: $(wildcard qterm/*.c qterm/*.h) $(OUT)/qterm-res.o
	$(CC) $(CFLAGS) -o $@ qterm/qterm.c $(OUT)/qterm-res.o $(LIBS)

checksums: all
	cd $(OUT) && sha256sum OpsConsole.scr QTerm.scr > SHA256SUMS.txt

clean:
	rm -rf $(OUT)

.PHONY: all checksums clean
