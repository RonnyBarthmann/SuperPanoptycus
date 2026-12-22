# SuperPanoptycus als UEFI-Programm (bare metal)

Der UEFI-Port startet das Spiel **direkt aus der Firmware, ohne Betriebssystem** (kein Linux, kein Windows, kein SDL). Er
benutzt den Software-Renderer ([RENDERING.md](RENDERING.md)) und eine eigene kleine Plattformschicht im Ordner `efi/`.
Das Spiel im Hauptverzeichnis wird dafür **nicht verändert**; die wenigen Anpassungen außerhalb von `efi/` stehen hinter
`#ifdef SUPERPANOPTYCUS_UEFI` (`mapgen.c`, `maps.c`, `sdl_wrapper_sw.c`).

Zielplattform: **x86-64 mit UEFI** (ein Boot-Medium). Es enthält zwei Programme:

* `EFI/BOOT/BOOTX64.EFI` ist der **Launcher** ([LAUNCHER.md](LAUNCHER.md)), das Hauptmenü. Er benutzt nur eine kleine Speicher-Arena
  (256 MB, `EFI_ARENA_MAX_MB`), damit das Spiel danach den übrigen RAM bekommt.
* `EFI/superpanoptycus/GAME.EFI` ist das Spiel. Der Launcher lädt es per `LoadImage`/`StartImage` vom selben Datenträger und gibt die
  Parameter als `LoadOptions` (UTF-16-Zeichenkette, nur druckbares ASCII) mit; `efi_start.c` macht daraus die Argumente für `main()`
  (zusätzlich zum immer gesetzten `--software`). Solange das Spiel läuft, gibt der Launcher nichts aus (Framebuffer und Konsole bleiben
  dem Spiel). Danach öffnet er sein Menü neu. Im UEFI-Launcher gibt es immer auch *Savegame Editor* und *Map-Vorschau*.

Ungetestet auf echter Hardware/QEMU: Der Launcher wurde nur gebaut und gelinkt (hier standen weder QEMU noch OVMF zur Verfügung).

## 1. Bauen und starten

```
cd efi
make              # -> build/superpanoptycus-efi.iso   (CD/DVD, USB-Stick per dd, Ventoy)
make DEBUG=1      # Debug-Build mit HUD (siehe unten) und COM1-Log
make run          # qemu-system-x86_64 + OVMF (mind. -m 2G)
make clean
```

Benötigt: `clang`, `lld` (`lld-link`), `python3`, `mtools`, `dosfstools`, `xorriso`; für `make run` zusätzlich `qemu-system-x86` und `ovmf`
(Befehle: [COMPILE.md](COMPILE.md)). GitHub Actions (`uefi.yml`) baut bei jedem Push `superpanoptycus-uefi.iso` und
`superpanoptycus-uefi-debug.iso` (Artifact `superpanoptycus-uefi-iso`).

Das ISO ist **hybrid** (GPT + El-Torito-ESP): Es bootet von CD/DVD und, per `dd if=superpanoptycus-uefi.iso of=/dev/sdX`, von einem USB-Stick.
Secure Boot muss aus sein (das Programm ist nicht signiert).

## 2. Wie ist der Port aufgebaut?

Kompiliert wird mit `clang --target=x86_64-unknown-windows-gnu` (PE/COFF mit MS-x64-ABI = UEFI-ABI), `-ffreestanding`, ohne die
Windows-Makros (`-U_WIN32` …), damit der Spielcode den „Unix“-Zweig nimmt; gelinkt mit `lld-link /subsystem:efi_application`.
Das Spiel selbst wird mit `-DSUPERPANOPTYCUS_UEFI` übersetzt:

| Gruppe | Dateien |
|---|---|
| Spiel (unverändert, aus dem Hauptverzeichnis) | `main config items raster mapgen pngout export game sdl_wrapper_sw` |
| Plattform (`efi/`) | `efi_start efi_mem efi_libc efi_stdio efi_threads efi_gfx efi_input sdl_wrapper_efi` |
| Shims | `efi/include/` (`SDL.h`, `SDL_image.h`, `ctype.h`, `math.h`, `stdio.h`, `stdlib.h`, `string.h`, `time.h`, `zlib.h`, `sys/`) |
| Daten | `tools/embed.py` bettet `data/*.dat`, `superpanoptycus.conf`, `superpanoptycus.default.conf` als C-Arrays ein |

| Datei | Aufgabe |
|---|---|
| `efi_start.c` | Einstieg `efi_main`, **Stackwechsel** auf einen großen Stack, Konsole, Zeit (TSC), Beenden. Ruft `main(2, {"superpanoptycus", "--software"})` auf. |
| `efi_mem.c` | **Speicher:** nimmt fast den gesamten freien Speicher aus der UEFI-Speicherkarte (ein Teil, mindestens 48 MB bzw. 1/6, bleibt der Firmware) als Arena und verwaltet ihn mit einem **threadsicheren Allocator** (Boundary Tags, getrennte Listen). Weniger als 64 MB: Abbruch mit Meldung; empfohlen ≥ 1 GB. |
| `efi_libc.c` | Mini-libc: `string`, `stdlib`, `math` (x87), `time`. `getenv` liefert immer `NULL`. |
| `efi_stdio.c` | `printf`-Engine und **FILE-Schicht** (siehe „Dateien und Speichern“). |
| `efi_threads.c` | SDL-Threads, Mutex und Condition auf **Hilfsprozessoren** (`EFI_MP_SERVICES`). |
| `efi_gfx.c` | Grafik über **GOP**. |
| `efi_input.c` | Tastatur, Maus, Tablet/Touch. |
| `sdl_wrapper_efi.c` | **Ersatz für `sdl_wrapper.c`:** die öffentliche API (`sdl_wrapper.h`) läuft komplett über `sdl_wrapper_sw.c`; Ausgabe über GOP, Eingabe über UEFI-Protokolle. Zeichnet einen Software-Mauszeiger mit Save-Under. |

## 3. Unterschiede zur Desktop-Version

### Start und Konfiguration
* **Keine Kommandozeile, keine Umgebungsvariablen.** Der Start läuft immer wie `--software`. `--editor`, `--mapview`, `--dumpmaps`,
  `--local` und alle `SUPERPANOPTYCUS_*`-Variablen stehen nicht zur Verfügung (`getenv` liefert `NULL`). Die Debug-Variante setzt intern nur
  `SUPERPANOPTYCUS_FPS`.
* **Eingebettete Konfiguration:** `superpanoptycus.conf` ist mit `force_software = 1` im Programm; ebenso alle `data/*.dat`.
  Änderungen am Balancing erfordern ein neues Bauen **oder** eine Datei `\superpanoptycus\<name>` auf einem beschreibbaren Datenträger (siehe unten).
* `map_workers`, `sw_threads` werden an die **tatsächlich freien Hilfsprozessoren** angepasst; fehlt MP-Unterstützung, läuft alles auf
  einem Kern (`MapgenStart` begrenzt Worker auf `freie APs − 1`).

### Grafik
* GOP-Framebuffer; versucht **1920 × 1080**, sonst den aktuellen Firmware-Modus. Das Spiel zeichnet in einen **Schattenpuffer**, der
  einmal je Bild in **einem Durchgang** (SSE2, AVX wenn freigegeben, **Non-Temporal-Stores**) in den Framebuffer kopiert wird; wenn
  möglich wird der Framebuffer über die DXE-Services als *Write-Combining* markiert. Alternativ `Blt` des GOP.
* Ein **Software-Mauszeiger** (12 × 19) wird mit Save-Under über das Bild gelegt.

### Eingabe
* **Tastatur** über *Simple Text Input Ex*. UEFI kennt kein „Taste losgelassen“, darum ist **F1 ein Umschalter** (Skill-Hilfe an/aus).
  **Bild hoch / Bild runter = Mausrad.**
* **Maus** (Simple Pointer): relativ, auf Zähler/mm normiert; **Tablet/Touch** (Absolute Pointer): absolut.
* Es gibt keine Zwei-Finger-Zoom-Geste und keine Android-Touch-Buttons.

### Dateien und Speichern
Die FILE-Schicht liest in dieser Reihenfolge: **(1)** Arbeitsspeicher (was in dieser Sitzung geschrieben wurde; mit dem Launcher: der
**gemeinsame Dateispeicher**, siehe unten),
**(2)** ein **beschreibbarer FAT-Datenträger mit Ordner `\superpanoptycus`**, **(3)** die eingebetteten Dateien.

* **Speichern** (Spielstand `superpanoptycus.dat` und Konfiguration) funktioniert nur, wenn ein *weiterer* beschreibbarer FAT-Datenträger
  (nicht das Boot-Medium; z. B. ein zweiter USB-Stick oder eine QEMU-Platte) mit einem Ordner `\superpanoptycus` vorhanden ist.
  Sonst bleibt der Spielstand **nur im Arbeitsspeicher** und ist nach dem Ausschalten weg. Das ISO enthält dafür einen leeren Ordner
  `superpanoptycus` mit einer `LIESMICH.txt`.
* **Gemeinsamer Dateispeicher:** Der Launcher legt beim Start einen 8-MB-Block im Firmware-Speicher an (`AllocatePool`) und meldet ihn
  als Konfigurationstabelle unter einer eigenen GUID an (`efi_store_create`). Spiel, Savegame-Editor und Map-Vorschau finden ihn beim
  ersten Dateizugriff und legen jede geschriebene Datei dort ab (feste Tabelle, 48 Dateien; eine Datei behält ihren Platz, solange sie nicht
  wächst). So sieht der Editor den Spielstand des Spiels, **auch ohne** beschreibbaren Datenträger, solange der Launcher läuft. Beim
  Beenden des Launchers wird der Block freigegeben. Ohne Launcher (Spiel direkt gestartet) bleibt es beim lokalen RAM-Overlay. Das
  Schreiben auf einen FAT-Datenträger geschieht zusätzlich wie bisher bei jedem Schließen (Write-Through).
* `remove` und `rename` wirken auf RAM **und** FAT-Datenträger (das Spiel speichert erst in `superpanoptycus.dat.tmp` und benennt dann um).
* Dort abgelegte `.dat`/`.conf`-Dateien **überschreiben** die eingebetteten – so lässt sich das Balancing ohne Neubau ändern.

### Nicht verfügbar
* **PNG-Export** (zlib-Shim ohne Funktion), `sscanf` ist ein Stub. Savegame-Editor (`--editor`) und Map-Vorschau (`--livemap`) sind Teil des Spiels und werden über den Launcher gestartet.
* Zeit ist **UTC** (Offline-Fortschritt rechnet mit der Uhr der Firmware).
* Kein Netzwerk, kein Ton.

## 4. Threads und Hilfsprozessoren

`efi_threads.c` setzt `SDL_CreateThread` & Co. auf `EFI_MP_SERVICES` um: **jeder Thread läuft dauerhaft auf einem eigenen Hilfsprozessor
(AP)**. Zwei Regeln:

* APs dürfen **keine Firmware-Dienste** aufrufen. Spiel-Worker rechnen deshalb nur und benutzen `malloc`/`free` (eigener threadsicherer Allocator).
* Es gibt höchstens `MAX_APS = 255` Hilfsprozessoren; jeder bekommt einen 2-MB-Stack. Renderer-Threads und Kartenerzeugung teilen sich die freien APs.

Im Debug-HUD (unten) sieht man die Verteilung.

## 5. Debug-Build (`make DEBUG=1`)

Oben links stehen acht Zeilen mit je zwei Zahlen (negative mit `-`). Zeilen 1–6 betreffen die Zeigergeräte.

| Zeile | Linke Zahl | Rechte Zahl |
|---|---|---|
| 1 | Anzahl Maus-Geräte (Simple Pointer) | Anzahl Absolute-Pointer-Geräte |
| 2 | Auflösung X (Zähler/mm) der ersten Maus | Auflösung Y |
| 3 | letzte rohe Bewegung X | letzte rohe Bewegung Y |
| 4 | Anzahl Bewegungsmeldungen | letzter GetState-Fehlercode (0 = keiner) |
| 5 | Absolut-Zeiger: Position X | Position Y |
| 6 | Absolut-Zeiger: Maximum X | Maximum Y |
| 7 | logische CPUs insgesamt | davon noch frei (Rest nutzen Renderer/Kartengenerator) |
| 8 | Bilder pro Sekunde × 10 (350 = 35,0 fps) | Zeit pro Bild in ms |

Außerdem schreibt der Debug-Build Meldungen (u. a. Renderer-Threads, `fps`-Zeilen) auf **COM1** (QEMU: `-serial file:log.txt`).

## 6. Tipps

* In QEMU: `make run` (Maschine q35, 2 GB, 4 CPUs, VGA 1920 × 1080, USB-Tablet). Für Speichern eine FAT-Platte mit Ordner `superpanoptycus`
  als zweites Laufwerk anhängen, z. B. `-drive file=fat:rw:/pfad/zum/ordner,format=raw,if=none,id=d -device usb-storage,drive=d`.
* Läuft das Bild langsam, zeigt Zeile 7 des Debug-HUD, wie viele Hilfsprozessoren die Firmware meldet (VMs: `-smp 4` oder mehr).
* Flackert/steht die Maus, helfen Zeilen 1–6 bei der Diagnose (Anzahl Geräte, Rohwerte).
