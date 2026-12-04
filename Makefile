# Builds both screensavers with MinGW-w64 (32-bit, so they run on 32- and 64-bit Windows).
#
#   Linux (Debian/Ubuntu):   sudo apt install gcc-mingw-w64-i686   then   make
#   Windows (MSYS2, MINGW32 shell):   pacman -S make mingw-w64-i686-gcc   then   make CC=gcc WINDRES=windres
#
# Output goes to build/.  "make checksums" also writes build/SHA256SUMS.txt.
#
# "make linux" builds the Linux (X11 / XScreenSaver) versions into build/linux/; run it on Linux.
#   Needs:  sudo apt install gcc make pkg-config libx11-dev libxrandr-dev libxinerama-dev libcairo2-dev
#   "make linux-dist" also packs them with their XScreenSaver settings files and install.sh.
#
# "make web" rebuilds the browser version (docs/ops.wasm, docs/qterm.wasm) from the same C source.
#   Needs clang with WebAssembly support:  sudo apt install clang lld wasi-libc libclang-rt-18-dev-wasm32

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

# QTerm draws the Ops Console panels, so it also depends on ops-console/*.h
$(OUT)/QTerm.scr: $(wildcard qterm/*.c qterm/*.h ops-console/*.h) $(OUT)/qterm-res.o
	$(CC) $(CFLAGS) -o $@ qterm/qterm.c $(OUT)/qterm-res.o $(LIBS)

WASMCC    = clang
WASMFLAGS = --target=wasm32-wasi -O2 -flto -Iweb -nostartfiles -Wl,--no-entry -Wl,--strip-all \
            -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable

web: docs/ops.wasm docs/qterm.wasm

docs/ops.wasm: web/ops_web.c web/gdiweb.h $(wildcard ops-console/*.c ops-console/*.h)
	$(WASMCC) $(WASMFLAGS) -o $@ web/ops_web.c -lm

docs/qterm.wasm: web/qterm_web.c web/gdiweb.h $(wildcard qterm/*.c qterm/*.h ops-console/*.h)
	$(WASMCC) $(WASMFLAGS) -o $@ web/qterm_web.c -lm

LINUXCC    = gcc
LINUXFLAGS = -O2 -Wall -Wno-unused-function -Ilinux $(shell pkg-config --cflags cairo)
LINUXLIBS  = $(shell pkg-config --libs cairo x11 xrandr xinerama) -lm
LINUXOUT   = $(OUT)/linux
LINUXPKG   = ScreenSavers-linux-$(shell uname -m)

linux: $(LINUXOUT)/opsconsole $(LINUXOUT)/qterm

$(LINUXOUT):
	mkdir -p $(LINUXOUT)

$(LINUXOUT)/opsconsole: linux/opsconsole_x11.c linux/gdilinux.h linux/xhost.h $(wildcard ops-console/*.c ops-console/*.h) | $(LINUXOUT)
	$(LINUXCC) $(LINUXFLAGS) -o $@ linux/opsconsole_x11.c $(LINUXLIBS)

# QTerm draws the Ops Console panels, so it also depends on ops-console/*.h
$(LINUXOUT)/qterm: linux/qterm_x11.c linux/gdilinux.h linux/xhost.h $(wildcard qterm/*.c qterm/*.h ops-console/*.h) | $(LINUXOUT)
	$(LINUXCC) $(LINUXFLAGS) -o $@ linux/qterm_x11.c $(LINUXLIBS)

linux-dist: linux
	rm -rf $(LINUXOUT)/$(LINUXPKG)
	mkdir -p $(LINUXOUT)/$(LINUXPKG)
	cp $(LINUXOUT)/opsconsole $(LINUXOUT)/qterm linux/opsconsole.xml linux/qterm.xml linux/install.sh linux/README.md LICENSE $(LINUXOUT)/$(LINUXPKG)/
	strip $(LINUXOUT)/$(LINUXPKG)/opsconsole $(LINUXOUT)/$(LINUXPKG)/qterm
	chmod 755 $(LINUXOUT)/$(LINUXPKG)/install.sh
	tar -C $(LINUXOUT) -czf $(OUT)/$(LINUXPKG).tar.gz $(LINUXPKG)

checksums: all
	cd $(OUT) && sha256sum OpsConsole.scr QTerm.scr > SHA256SUMS.txt

clean:
	rm -rf $(OUT)

.PHONY: all web linux linux-dist checksums clean
