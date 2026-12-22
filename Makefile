CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 $(shell pkg-config --cflags sdl2 SDL2_image)
LDFLAGS = $(shell pkg-config --libs sdl2 SDL2_image) -lz -lm $(if $(filter Linux,$(shell uname -s)),-ldl)

TARGET  = superpanoptycus
SRCS    = main.c sdl_wrapper.c sdl_wrapper_sw.c config.c items.c raster.c mapgen.c pngout.c export.c game.c
OBJS    = $(SRCS:.c=.o)

LAUNCHER = launcher
LSRCS   = config.c items.c raster.c sdl_wrapper.c sdl_wrapper_sw.c pngout.c

all: $(TARGET) $(LAUNCHER)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c FORCE
	$(CC) $(CFLAGS) -c $< -o $@

# Launcher: kleines Hauptmenü, das das Spiel startet (eigenes Programm, siehe doc/LAUNCHER.md)
$(LAUNCHER): launcher.c ui.c gfx.c $(LSRCS)
	$(CC) $(CFLAGS) -o $@ launcher.c $(LSRCS) $(LDFLAGS)

clean:
	rm -f $(OBJS) $(TARGET) $(LAUNCHER) savegame-parser

# Entwicklungswerkzeug (nicht Teil der fertigen Builds): Spielstand-Disassembler ohne SDL: ./savegame-parser [--local] [--all] [Datei]
savegame-parser: tools/savegame-parser.c tools/savegame-parser.h items.c config.c
	$(CC) $(CFLAGS) -I. -DSAVEPARSER_MAIN -o $@ tools/savegame-parser.c items.c config.c -lm

# Test der Item-Logik (Strings, Verstärkung, Tabellen); läuft im Ordner tests/
test-items:
	mkdir -p tests/bin
	$(CC) $(CFLAGS) -o tests/bin/test_items tests/test_items.c items.c config.c -lm
	cd tests && bin/test_items

# Test der Zwei-Finger-Zoom-Geste (ohne Display)
test-view:
	mkdir -p tests/bin
	$(CC) $(CFLAGS) -o tests/bin/test_view tests/test_view.c sdl_wrapper.c sdl_wrapper_sw.c $(LDFLAGS)
	SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1 tests/bin/test_view

# ---- Android (superpanoptycus.apk) ----
# make android-init   einmalig: JDK 17, Android SDK und NDK nach .toolchain/ laden (ca. 2 GB)
# make android        baut android/build/superpanoptycus.apk (richtet bei Bedarf zuerst die Toolchain ein)
#                     BUILD_TYPE=Debug make android  -> Debug-APK
android-init:
	./android/init.sh

android:
	@if [ -z "$$ANDROID_HOME" ] && [ ! -f .toolchain/.ready ]; then ./android/init.sh; fi
	./android/build.sh

# Test der Kartenerzeugung / Chunk-Verwaltung (Threads, Speichergrenze) und Vorschau-Bilder (PPM)
test-nav:
	mkdir -p tests/bin
	$(CC) $(CFLAGS) -O1 -Wno-unused-function -o tests/bin/test_nav tests/test_nav.c mapgen.c raster.c $(LDFLAGS)
	tests/bin/test_nav

test-mapgen:
	mkdir -p tests/bin
	$(CC) $(CFLAGS) -O1 -o tests/bin/test_mapgen tests/test_mapgen.c mapgen.c raster.c $(LDFLAGS)
	tests/bin/test_mapgen

mapgen-preview:
	mkdir -p tests/bin
	$(CC) $(CFLAGS) -O2 -o tests/bin/mapgen_preview tests/mapgen_preview.c mapgen.c raster.c $(LDFLAGS)
	@echo "Aufruf: tests/bin/mapgen_preview STIL VARIANTE SEED PRAEFIX   (STIL 0 Feld, 1 Tempel, 2 Ruinen)"

.PHONY: all clean launcher savegame-parser FORCE test-items test-view test-mapgen test-nav mapgen-preview android android-init
