# Bauen (Compile)

Alle Befehle werden im Hauptverzeichnis des Repositorys ausgeführt (außer UEFI: dort im Ordner `efi/`).
Die Befehle für die Abhängigkeiten gelten für **Debian/Ubuntu**; Fedora/Arch haben entsprechende Pakete
(`SDL2-devel`, `SDL2_image-devel`, `zlib-devel` bzw. `sdl2`, `sdl2_image`, `zlib`).

## Übersicht

| Ziel | Befehl | Ergebnis |
|---|---|---|
| Spiel (Linux/Unix) | `make` | `./superpanoptycus` und `./launcher` |
| Nur der Launcher | `make launcher` | `./launcher` (Hauptmenü, siehe [LAUNCHER.md](LAUNCHER.md)) |
| Aufräumen | `make clean` | entfernt `*.o`, `superpanoptycus`, `savegame-parser` |
| Spielstand-Listing (Entwicklungswerkzeug) | `make savegame-parser` | `./savegame-parser` |
| Test Item-Logik | `make test-items` | baut und startet `tests/bin/test_items` (Item-Strings, Verstärkung, Tabellen) |
| Test Zwei-Finger-Zoom | `make test-view` | baut und startet `tests/bin/test_view` |
| Test Kartengenerator | `make test-mapgen` | baut und startet `tests/bin/test_mapgen` |
| Karten-Vorschaubilder | `make mapgen-preview` | `tests/bin/mapgen_preview` |
| Android-Toolchain einrichten | `make android-init` | `.toolchain/` (ca. 2 GB) |
| Android-APK | `make android` | `android/build/superpanoptycus.apk` |
| UEFI-ISO | `cd efi && make` | `efi/build/superpanoptycus-efi.iso` |
| UEFI-ISO mit Debug-HUD | `cd efi && make DEBUG=1` | wie oben, mit HUD und COM1-Log |
| UEFI in QEMU starten | `cd efi && make run` | startet `qemu-system-x86_64` mit OVMF |
| Windows (Cross-Build) | siehe unten | `superpanoptycus.exe` |

## 1. Desktop (Linux)

Abhängigkeiten:

```
sudo apt-get update && sudo apt-get install -y build-essential pkg-config libsdl2-dev libsdl2-image-dev zlib1g-dev
```

Bauen und starten:

```
make -j"$(nproc)"
./superpanoptycus
```

* Compiler: `gcc` (Variable `CC`), Standard C11, `-Wall -Wextra`. `CC=clang make` funktioniert ebenfalls.
* Gelinkt wird gegen SDL2, SDL2_image (über `pkg-config`), `zlib` (PNG-Export), `libm` und – unter Linux – `libdl`
  (der Software-Renderer lädt X11 zur Laufzeit). **Es wird kein X11-Entwicklungspaket benötigt.**
* Die Datei `game.c` bindet die meisten `.c`-Dateien per `#include` ein (siehe [SOURCECODE.md](SOURCECODE.md)); alle `*.o` hängen
  deshalb an `FORCE` und werden bei jedem `make` neu gebaut (das Projekt ist klein genug).
* Zur Laufzeit genügen `libsdl2` und `libsdl2-image` (`sudo apt-get install libsdl2-2.0-0 libsdl2-image-2.0-0`).
* `SUPERPANOPTYCUS_SOFTWARE`-Tests brauchen keine Grafikkarte: `SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1`.

## 2. Windows

Entweder auf Windows mit MSYS2/MinGW (`pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_image mingw-w64-x86_64-zlib make pkg-config`,
dann `make`), oder **cross unter Debian/Ubuntu** (so baut es auch GitHub Actions, Workflow `desktop.yml`):

```
sudo apt-get install -y --no-install-recommends mingw-w64 libz-mingw-w64-dev zip curl
# SDL2 und SDL2_image (mingw-Entwicklungspakete) von https://github.com/libsdl-org entpacken, dann:
x86_64-w64-mingw32-gcc -std=gnu11 -O2 -Wall -I<SDL2>/include/SDL2 -I<SDL2_image>/include/SDL2 \
    -o superpanoptycus.exe main.c sdl_wrapper.c sdl_wrapper_sw.c config.c items.c raster.c mapgen.c pngout.c export.c game.c \
    -L<SDL2>/lib -L<SDL2_image>/lib -lSDL2 -lSDL2_image -l:libz.a -lm -static-libgcc
```

Das fertige Paket enthält `superpanoptycus.exe`, die SDL2-DLLs, `data/`, `doc/`, `superpanoptycus-portable.bat`, `README.md`, `LICENSE`, `AUTHORS`, `CONTRIBUTORS`.

## 3. Fertige Pakete (GitHub Actions)

Jeder Push baut automatisch (Reiter *Actions*, Artifacts):

| Artifact | Inhalt |
|---|---|
| `superpanoptycus-linux` | `superpanoptycus-linux-x86_64.tar.gz`: `superpanoptycus`, `data/`, `doc/`, `superpanoptycus-portable.sh`, `README.md`, `LICENSE`, `AUTHORS`, `CONTRIBUTORS` (benötigt installierte `libsdl2`, `libsdl2-image`) |
| `superpanoptycus-windows` | `superpanoptycus-windows-x64.zip`: wie oben mit `superpanoptycus.exe`, SDL2-DLLs, `superpanoptycus-portable.bat` |
| `superpanoptycus-apk` | Android (siehe [ANDROID.md](ANDROID.md)) |
| `superpanoptycus-uefi-iso` | `superpanoptycus-uefi.iso` und `superpanoptycus-uefi-debug.iso` (siehe [UEFI.md](UEFI.md)) |

Das Entwicklungswerkzeug `savegame-parser` ist **nicht** in den fertigen Paketen enthalten.

## 4. Android

Einmalig (Linux): `curl`, `tar`, `unzip`, `git` müssen vorhanden sein:

```
sudo apt-get install -y curl tar unzip git
make android-init     # lädt JDK 17 + Android SDK/NDK nach .toolchain/ (ca. 2 GB)
make android          # -> android/build/superpanoptycus.apk   (BUILD_TYPE=Debug make android für Debug)
```

Details: [ANDROID.md](ANDROID.md).

**Updates ohne Deinstallieren:** Android akzeptiert eine neue APK nur mit derselben Signatur und einem nicht kleineren `versionCode`. `build.sh` setzt den `versionCode` bei jedem Build neu (Minuten seit 1970, überschreibbar mit `VERSION_CODE`) und benutzt den Schlüssel aus `ANDROID_KEYSTORE` (Datei, Passwort `android`, Alias `androiddebugkey`). In der CI kommt er aus dem GitHub-Secret `ANDROID_KEYSTORE_BASE64` (Base64 der Keystore-Datei). Ohne diese Variable wird ein neuer Debug-Schlüssel erzeugt und Updates über eine ältere APK sind nicht möglich.

## 5. UEFI

```
sudo apt-get install -y --no-install-recommends clang lld xorriso mtools dosfstools python3
# nur zum Ausprobieren in einer virtuellen Maschine:
sudo apt-get install -y qemu-system-x86 ovmf
cd efi && make            # -> efi/build/superpanoptycus-efi.iso
make DEBUG=1              # mit Debug-HUD und COM1-Log
make run                  # QEMU + OVMF, mind. 2 GB RAM
```

Das Spiel im Hauptverzeichnis wird dafür nicht verändert. Details: [UEFI.md](UEFI.md).

## 6. Entwicklungswerkzeuge und Tests

```
make savegame-parser && ./savegame-parser [--local] [--all] [Datei]     # Spielstand als lesbares Listing (ohne SDL)
make test-items                                                         # Item-Strings, Verstärkung, Tabellen
make test-view                                                          # Zwei-Finger-Zoom
make test-mapgen                                                        # Kartengenerator, Chunk-Verwaltung, Threads
make mapgen-preview && tests/bin/mapgen_preview STIL VARIANTE SEED PRÄFIX
```

`savegame-parser` (Quelle `tools/savegame-parser.c`) liest einen Spielstand und schreibt Adresse, Bytes und Deutung je Feld
(z. B. `0740: 1C 00 00 00 - Level = 28`); die Adressen stammen per `offsetof` aus den Strukturen in `core.h`, bleiben bei
Formatänderungen also automatisch passend. Es ist ein reines Entwicklungswerkzeug.

Weitere Testprogramme liegen in `tests/` (`test_items.c`, `test_export.c`, `test_sw.c`); sie haben kein Make-Ziel und werden von Hand
gegen die jeweils nötigen Quelldateien gebaut (Beispiel im Kopfkommentar der Datei).

## 7. Eigene Änderungen am Build

* Neue `.c`-Datei, die **eigenständig** kompiliert wird: in `SRCS` im `Makefile`, in `GAME` in `efi/Makefile`, in `android/.../Android.mk`
  und in der `SRCS`-Zeile des Windows-Jobs in `.github/workflows/desktop.yml` eintragen.
* Neue `.c`-Datei, die von `game.c` **eingebunden** wird (wie `sim.c`): nur ein `#include` in `game.c`.
