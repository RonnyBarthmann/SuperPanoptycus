# SuperPanoptycus

> **Hinweis:** Dieser Fork von [IdleManager](https://github.com/RonnyBarthmann/IdleManager) ist **stark KI-generiert**
> („vibe-coded“, aufbauend auf einer nicht vibe-codierten Basis). Näheres steht in [CONTRIBUTORS](CONTRIBUTORS).

> **SuperPanoptycus** ist die **Sidescroller-Variante** von Panoptycus: gleiche Helden, Items und Spielstände, aber die Karten
> sind Seitenansichten mit Etagen, Leitern, Seilen, Höhlen und Geheimräumen, und Kisten liegen in der Karte.
> Spielstand übernehmen: `panoptycus.dat` nach `superpanoptycus.dat` in den Ordner `superpanoptycus` **kopieren**
> (Linux: `~/.local/share/superpanoptycus/`).

**SuperPanoptycus** ist ein **Idle-RPG-Manager** in C11 mit SDL2, im Stil von „Panoptyca“: Mehrere Helden laufen im **Autopilot** durch
zur Laufzeit erzeugte Karten, besiegen Monster, sammeln Kisten und werden durch Ausrüstung, Herstellen und Tränke stärker.
Das Projekt ist zugleich eine **technische Spielwiese**: Es gibt keine Bilddateien (alle Grafiken und Karten werden berechnet),
einen **Software-Renderer mit Streifen-Threads** und Ports für **Android** und **UEFI** (bootbar ohne Betriebssystem).

* Lizenz: **GNU GPL v3 oder neuer** ([LICENSE](LICENSE)) · Autor: Ronny Barthmann ([AUTHORS](AUTHORS)) · Mitwirkende: [CONTRIBUTORS](CONTRIBUTORS)

## Schnellstart

```
sudo apt-get install -y build-essential pkg-config libsdl2-dev libsdl2-image-dev zlib1g-dev   # Debian/Ubuntu
make -j"$(nproc)" && ./superpanoptycus
```

Fertige Pakete (Linux, Windows, Android-APK, UEFI-ISO) baut GitHub Actions bei jedem Push (Reiter *Actions*, Artifacts).
Alle Befehle und weitere Plattformen: [doc/COMPILE.md](doc/COMPILE.md).

## Das Spiel in Kürze

* **7 Klassen** (Ritter, Magier, Bogenschütze, Krieger, Assassine, Schamane, Priester), je 6 Skills (4 belegbar) und 24 Waffen;
  24 Rüstungssätze; bis zu **16 Heldenplätze**, freigeschaltet über das Spielerlevel.
* **6 Seltenheitsstufen** (Normal, Magisch, Selten, Einzigartig, Boss, Legendär; Kistenchance 1 : 10 … 1 : 1 000 000),
  **14 Ausrüstungsplätze**, dauerhafte Tränke, Ringe, Halsketten, Flügel; Herstellen und Zerlegen, Verbessern mit Verstärkungssteinen (Stufe 0–21), Diamanten-Shop mit Zeit-Limits, Schriftrollen (zeitlich begrenzte Boni).
* **10 Kapitel** (Level 1–100), je 10 Karten, dazu 10 Tempel und 10 Ruinen; Zwischenbosse und Endbosse.
* **Offline-Punkte:** für die Zeit, in der das Spiel aus war, gibt es Punkte (60 je Stunde, bis 36 h je Abwesenheit, höchstens 3000). Im Reiter *Offline* tauscht man sie gegen eine Stunde Schriftrollen-Wirkung oder eine Stunde nachgeholten Fortschritt.
* Ansichten: Vollbild pro Held, 2×2-Raster mit 4 speicherbaren Anordnungen, Menü-Reiter (Helden, Inventar, Herstellen, Shop, Karten, Einstellungen).
* Balancing vollständig in lesbaren Textdateien (`data/*.dat`, `superpanoptycus.conf`); Basis: [doc/Strength.ods](doc/Strength.ods).

Spielanleitung: **[doc/MANUAL.md](doc/MANUAL.md)**.

## Technik in Kürze

* **Alles prozedural:** Helden, Monster, Symbole (`gfx.c`, `fx.c`, `ui.c` mit `raster.c`) und die Karten (`mapgen.c`) werden beim Start bzw.
  während des Spiels erzeugt. Kartenstücke (Chunks, Standard 512 × 512) entstehen in Hintergrund-Threads innerhalb einer Speichergrenze
  und sind reine Funktionen der Koordinaten ([doc/MAPGEN.md](doc/MAPGEN.md)).
* **Autopilot:** Wegbaum mit Backtracking, Wegfindung mit Springen und Klettern, Watchdog; Skill- und Trank-Regeln; Monster-KI je Typ
  ([doc/AUTOPILOT.md](doc/AUTOPILOT.md)).
* **Ein Wrapper für alles:** Das Spiel kennt nur `sdl_wrapper.h`. Dahinter liegt entweder SDL mit GPU oder der **Software-Renderer**
  (`sdl_wrapper_sw.c`: Nearest-Neighbor, SWAR-Blending, Befehlsliste, Streifen-Threads; läuft auch direkt über X11 und im UEFI-Port)
  ([doc/RENDERING.md](doc/RENDERING.md)).
* **Plattformen:** Linux, Windows, Android ([doc/ANDROID.md](doc/ANDROID.md)), UEFI/bare metal ([doc/UEFI.md](doc/UEFI.md)).
* **Aufbau:** „Unity-Build“ – `game.c` bindet `sim.c`, `render.c`, `screens.c` usw. ein; Einstieg ist `main()` in `main.c`
  ([doc/SOURCECODE.md](doc/SOURCECODE.md)).

## Start und Parameter

```
./superpanoptycus [Parameter]
```

| Parameter | Wirkung |
|---|---|
| `--help`, `-h`, `/?` | Hilfe anzeigen und beenden (ein unbekannter Parameter zeigt „Unbekannter Parameter“ und die Hilfe) |
| `--local`, `--portable` | Einstellungen und Spielstand im Ordner `data/` statt im Benutzerverzeichnis (auch `superpanoptycus-portable.sh` / `.bat`) |
| `--software` | Software-Renderer erzwingen (kein GPU-Renderer nötig) |
| `--debug` | Entwicklermodus: zusätzliche Einstellungen (Sichtweite, Spielgeschwindigkeit, Autospeichern, Wandkollision), das 4×4-Raster (alle 16 Plätze) und die **God-View** (freie Kamera, siehe [doc/MANUAL.md](doc/MANUAL.md#entwicklermodus---debug)) |
| `--editor` | **Savegame-Editor** ([doc/EDITOR.md](doc/EDITOR.md)); mit `--touch` Touch-Bedienung (Slots markieren + set/get) |
| `--livemap`, `--mapview` | **Live-Vorschau** zum Entwerfen von `[layout]`-Blöcken ([doc/MAPGEN.md](doc/MAPGEN.md)) |
| `--dumpmaps [Ordner]` | alle Karten in allen Variationen als PNG ausgeben (ohne Fenster) |

Parameter lassen sich kombinieren (z. B. `./superpanoptycus --editor --local`). Hilfreiche **Umgebungsvariablen** (vollständige Liste in
[doc/CONFIG.md](doc/CONFIG.md)):

| Variable | Wirkung |
|---|---|
| `SUPERPANOPTYCUS_SOFTWARE_RENDERING=1` | wie `--software` |
| `SUPERPANOPTYCUS_SW_THREADS=n` | Zahl der Render-Threads des Software-Renderers (0 = aus, −1 = halbe Thread-Zahl) |
| `SUPERPANOPTYCUS_NOSHM=1` | beim direkten X11-Fenster kein MIT-SHM |
| `SUPERPANOPTYCUS_FPS=1` | Bildrate und Kartenstatistik auf stderr |

Dateien und Pfade:

| Datei | normal (Linux) | mit `--local` |
|---|---|---|
| Einstellungen | `~/.config/superpanoptycus/superpanoptycus.conf` | `data/superpanoptycus.conf` |
| Spielstand | `~/.local/share/superpanoptycus/superpanoptycus.dat` | `data/superpanoptycus.dat` |

Unter Windows liegen beide Dateien in `%APPDATA%\superpanoptycus`. Fehlt `superpanoptycus.conf`, wird sie aus `data/superpanoptycus.default.conf` angelegt.

## Wichtigste Tasten

`Tab` / `Shift+Tab` Ansichten wechseln · `a` Autopilot · `n` Auto-Weiter · `q w e r` Skills · `1`–`3` Tränke · `g` Kisten einsammeln ·
`F1` (gehalten) Skill-Hilfe · Maus: Klick = laufen, Klick auf Monster = angreifen · `Esc` zurück/beenden. Alle Tasten: [doc/MANUAL.md](doc/MANUAL.md).

## Dokumentation

| Datei | Inhalt |
|---|---|
| [doc/MANUAL.md](doc/MANUAL.md) | Handbuch für Spieler: Ziel, Klassen, Skills, Items, Shop, Kapitel, Bedienung |
| [doc/CONFIG.md](doc/CONFIG.md) | `superpanoptycus.conf` Zeile für Zeile, Datendateien, Parameter, Umgebungsvariablen |
| [doc/EDITOR.md](doc/EDITOR.md) | Savegame-Editor: Ansichten, Editor-Slot, Bedienung |
| [doc/COMPILE.md](doc/COMPILE.md) | alle Make-Ziele, Abhängigkeiten (Debian/Ubuntu-Einzeiler) |
| [doc/SOURCECODE.md](doc/SOURCECODE.md) | Quellcode-Überblick: Dateien, feste Werte, Orientierung |
| [doc/MAPGEN.md](doc/MAPGEN.md) | Kartengenerator: Seed, `[layout]`, Chunks, Threads, `--mapview` |
| [doc/MISC.md](doc/MISC.md) | Test-Haken, Debug-Tasten, Testprogramme, Entwicklerwerkzeuge |
| [doc/LAUNCHER.md](doc/LAUNCHER.md) | Launcher: Hauptmenü, das das Spiel startet (Knöpfe, launcher.conf) |
| [doc/AUTOPILOT.md](doc/AUTOPILOT.md) | Helden-KI und Monster-KI |
| [doc/RENDERING.md](doc/RENDERING.md) | Software-Renderer |
| [doc/UEFI.md](doc/UEFI.md) | UEFI-Port |
| [doc/ANDROID.md](doc/ANDROID.md) | Android-Port |
| [doc/Strength.ods](doc/Strength.ods) | Balancing-Tabelle (Quelle für `data/strength.dat`) |

## Verzeichnisse

| Ordner | Inhalt |
|---|---|
| `*.c`, `*.h` | Spiel (Hauptverzeichnis) |
| `data/` | Daten- und Konfigurationsdateien |
| `doc/` | Dokumentation (wird in den Desktop-Paketen mitgeliefert) |
| `android/` | Android-Port (Vorlage, Build-Skripte) |
| `efi/` | UEFI-Port |
| `tests/` | Testprogramme |
| `tools/` | Entwicklungswerkzeug `savegame-parser` (nur `make savegame-parser`, nicht in fertigen Paketen) |
| `.github/workflows/` | CI: Desktop-Pakete, Android-APK, UEFI-ISO |

## Mitmachen

Issues und Pull Requests sind willkommen. Die Dokumentation nennt für jede Änderung den passenden Ort im Quelltext
([doc/SOURCECODE.md](doc/SOURCECODE.md), Abschnitt „Wie finde ich mich zurecht?“). Bitte Änderungen am Spielstandformat und am Balancing
vorher abstimmen.

## Lizenz

GNU General Public License, Version 3 oder (nach Ihrer Wahl) jede spätere Version – siehe [LICENSE](LICENSE).
