# Gekido Collection
#   make            Linux: GekidoCollection-Setup
#   make windows    Windows: GekidoCollection-Setup.exe (mingw-w64; SDLW = SDL2 mingw dev package)
#   make package    Windows release folder in dist/
CC      ?= gcc
SDLW    ?= SDL2-mingw/x86_64-w64-mingw32
WCC     ?= x86_64-w64-mingw32-gcc
WINDRES ?= x86_64-w64-mingw32-windres
SETUP    = setup/setup.c setup/art_data.c
LAUNCH   = launcher/launcher.c setup/art_data.c
LDEPS    = launcher/extras.c
DEPS     = common/ui.h setup/sha1.h

all: GekidoCollection-Setup GekidoCollection
GekidoCollection-Setup: $(SETUP) $(DEPS)
	$(CC) -O2 -w -o $@ $(SETUP) `sdl2-config --cflags --libs` -lm
GekidoCollection: $(LAUNCH) $(LDEPS) $(DEPS)
	$(CC) -O2 -w -o $@ $(LAUNCH) `sdl2-config --cflags --libs` -lm

wbuild/icon.o: win/icon.rc win/icon.ico win/setup.manifest
	@mkdir -p wbuild; $(WINDRES) --include-dir win win/icon.rc -O coff -o $@
GekidoCollection-Setup.exe: $(SETUP) $(DEPS) wbuild/icon.o
	$(WCC) -O2 -w -I$(SDLW)/include/SDL2 -Dmain=SDL_main -o $@ $(SETUP) wbuild/icon.o \
	    -L$(SDLW)/lib -lmingw32 -lSDL2main -lSDL2 -mwindows -lcomdlg32 -lole32 -lshell32 -luuid -static-libgcc
wbuild/launcher_icon.o: win/launcher.rc win/icon.ico
	@mkdir -p wbuild; $(WINDRES) --include-dir win win/launcher.rc -O coff -o $@
GekidoCollection.exe: $(LAUNCH) $(LDEPS) $(DEPS) wbuild/launcher_icon.o
	$(WCC) -O2 -w -I$(SDLW)/include/SDL2 -Dmain=SDL_main -o $@ $(LAUNCH) wbuild/launcher_icon.o \
	    -L$(SDLW)/lib -lmingw32 -lSDL2main -lSDL2 -mwindows -lshell32 -static-libgcc
windows: GekidoCollection-Setup.exe GekidoCollection.exe

package: windows
	rm -rf dist/GekidoCollection && mkdir -p dist/GekidoCollection
	cp GekidoCollection-Setup.exe GekidoCollection.exe $(SDLW)/bin/SDL2.dll setup/build_all.sh LEGGIMI.txt README.txt dist/GekidoCollection/
	mkdir -p dist/GekidoCollection/licenses && cp art/OFL-*.txt dist/GekidoCollection/licenses/
	mkdir -p dist/GekidoCollection/extras/history && cp extras/history/*.txt dist/GekidoCollection/extras/history/

clean:
	rm -rf wbuild dist GekidoCollection-Setup GekidoCollection-Setup.exe GekidoCollection GekidoCollection.exe
.PHONY: all windows package clean
