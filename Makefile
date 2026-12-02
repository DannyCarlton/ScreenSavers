# Builds both screensavers with MinGW-w64 (32-bit, so they run on 32- and 64-bit Windows).
#
#   Linux (Debian/Ubuntu):   sudo apt install gcc-mingw-w64-i686   then   make
#   Windows (MSYS2, MINGW32 shell):   pacman -S make mingw-w64-i686-gcc   then   make CC=gcc WINDRES=windres
#
# Output goes to build/.  "make checksums" also writes build/SHA256SUMS.txt.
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

checksums: all
	cd $(OUT) && sha256sum OpsConsole.scr QTerm.scr > SHA256SUMS.txt

clean:
	rm -rf $(OUT)

.PHONY: all web checksums clean
