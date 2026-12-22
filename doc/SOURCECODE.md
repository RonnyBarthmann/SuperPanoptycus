# Quellcode-Überblick

SuperPanoptycus ist in **C11** geschrieben, ohne C++ und ohne Engine. Gezeichnet wird ausschließlich über einen dünnen Wrapper
(`sdl_wrapper.h`), alles Weitere (Grafiken, Karten, Spielregeln) steht im eigenen Code.

## 1. Einstiegspunkt und Programmablauf

```
main()                         main.c          Parameter lesen, Pfade, Konfiguration laden, Fenster öffnen
 ├─ PathsInit(local)           config.c        Orte von superpanoptycus.conf / superpanoptycus.dat
 ├─ GameLoadConfigs()          game.c          superpanoptycus.conf + data/*.dat laden (Fehler -> Abbruch)
 ├─ SDL_Wrapper_Init()         sdl_wrapper.c   Fenster (Hardware- oder Software-Renderer)
 └─ GameMain()                 game.c          Hauptschleife (oder EditorMain / GameLivemap / GameDumpMaps)
      ├─ InitMaps(), Grafiken erzeugen (gfx.c, fx.c, ui.c), Spielstand laden, OfflineGrantPoints()
      └─ Schleife je Bild:   Eingaben -> SimStep() (60 Ticks/s, feste Schrittweite) -> MapgenFrame() ->
                              Zeichnen (screens.c / render.c) -> FlipBuffers() ; alle autosave_seconds: SaveGame()
```

* `main()` steht in **`main.c`** (58 Zeilen). Parameter: siehe [CONFIG.md](CONFIG.md).
* Die Simulation läuft in **festen Ticks** (60/s, `FPS`) mit einem Zeitkonto (`simAcc`, `gamespeed`); die Bildrate ist davon unabhängig.
  Offline-Fortschritt ruft dieselbe `SimStep()` in einer Schleife auf.
* Alle Spielzustände sind **globale Arrays** (`heroes[]`, `instances[]`, `player`, `Stages[]`); es gibt keine Objekte, keine
  dynamische Verwaltung außer Karten-Chunks. Der Spielstand ist ein binäres Abbild dieser Strukturen (`SAVE_MAGIC` in `game.c`).

## 2. „Unity-Build“: was wird zusammen übersetzt?

`game.c` bindet per `#include` ein: **`gfx.c`, `ui.c`, `maps.c`, `data.c`, `fx.c`, `sim.c`, `render.c`, `screens.c`, `godview.c`, `editor.c`, `livemap.c`**.
Sie sind also *Abschnitte von game.c*, teilen sich `static`-Variablen und haben keine eigenen Header. Eigenständig übersetzt
werden: `main.c`, `sdl_wrapper.c`, `sdl_wrapper_sw.c`, `config.c`, `items.c`, `raster.c`, `mapgen.c`, `pngout.c`, `export.c`
(Liste `SRCS` im `Makefile`).

## 3. Welche Datei enthält was?

| Datei | Inhalt |
|---|---|
| `main.c` | `main()`, Kommandozeile, Start |
| `game.c` / `game.h` | Hauptschleife, Speichern/Laden (`SaveGame`, Spielstandformat), Offline-Fortschritt, Tastenbehandlung (`HandleKey`), Test-Haken (Umgebungsvariablen), bindet die Abschnitte ein |
| `sim.c` | **Simulation**: Helden, Inventar, Karten-Instanzen, Monster-KI, Kampf, Skills, Projektile, Kisten, Autopilot, Shop, Herstellen (`CraftRecipeDo`), Zerlegen (`DisassembleItem`), Verstärkung (`UpgradeItemPtr`), Schriftrollen, Diamanten-Shop (`ShopBuyOffer`, Limits) ([AUTOPILOT.md](AUTOPILOT.md)) |
| `nav.c` | Wegfindung und Bewegung auf dem Kachelraster (laufen, klettern, springen, fallen) |
| `data.c` | Spieldaten: **Skill-Tabelle** `SkillDefs`, Monstertypen, Kartenvorlagen (`maps.dat` lesen), Kapitel, Tempel, Ruinen |
| `render.c` | Darstellung: Texturen, Monster-Sprites, Heldenansicht, HUD, Projektile, Effekte |
| `screens.c` | Bildschirme: Vollbild-Held, 2×2-Raster, Menü-Reiter (Helden, Inventar, Herstellen, Shop, Karten, Einstellungen) |
| `godview.c` | (nur mit --debug) God-View: freie, per Mausrad unbegrenzt zoombare Kamera über den gesamten Adressraum aller Maps; Raster hat zusätzlich die 4×4-Anordnung (Layout 4) |
| `ui.c` | UI-Bausteine: Text/Schrift (`font_data.inc`, `font_atlas.inc`), Panels, Buttons, Zahlenfelder, Item-Slots, Piktogramme; logisches Koordinatensystem 1920 × 1080 |
| `gfx.c` | prozedural erzeugte Grafiken (Helden, Monster, Symbole) mit dem Rasterizer `raster.c` |
| `fx.c` | Effekt-Texturen (Screen-Blending) und Skill-Icons |
| `maps.c` | Karten-Chunks zeichnen und Kollision abfragen (Brücke zum Generator) |
| `editor.c` | Savegame-Editor ([EDITOR.md](EDITOR.md)) |
| `livemap.c` | `--livemap`/`--mapview` und `--dumpmaps` ([MAPGEN.md](MAPGEN.md)) |
| `items.c` / `items.h` | Item-System: Stufen, Klassen, Kategorien, Namen (Waffen, Rüstungen), Stärke, Rezepte aus `craft.dat`, Zerlegen, Klassen-/Stufen-Konfiguration laden |
| `config.c` / `config.h` | Konfigurationsparser (`ConfLoad`, `ConfNum` …), `superpanoptycus.conf` (X-Makro-Liste `CFG_LIST`), Pfade (`PathsInit`, `PathSave`) |
| `core.h` | Konstanten und Strukturen (`Hero`, `Monster`, `Projectile`, `SkillDef`, `StageDef`, `Template`, `Instance`, `Player`) |
| `mapgen.c` / `mapgen.h` | Kartengenerator und Chunk-Verwaltung ([MAPGEN.md](MAPGEN.md)) |
| `raster.c` / `raster.h` | kleiner Software-Rasterizer mit Kantenglättung (für Grafiken und Karten) |
| `export.c` / `export.h`, `pngout.c` / `pngout.h` | PNG-Ausgabe (Kartenexport, Vorschau); braucht zlib |
| `sdl_wrapper.c` / `.h` | **die** Schnittstelle zu Fenster, Eingabe und Zeichnen; Hardware-Pfad (SDL_Renderer) |
| `sdl_wrapper_sw.c` / `.h` | Software-Renderer ([RENDERING.md](RENDERING.md)) |
| `view.h` | Zwei-Finger-Zoom (reine Rechenfunktionen, testbar) |
| `font_data.inc`, `font_atlas.inc` | eingebettete Schrift |
| `data/craft.dat` | Herstellungsrezepte (geladen in `items.c`, `LoadCraft`) |
| `data/shop.dat` | Shop-Angebote (geladen in `data.c`, `LoadShopConf`) |
| `tools/savegame-parser.[ch]` | Entwicklungswerkzeug: Spielstand als Listing (`make savegame-parser`) |
| `tests/` | Testprogramme |
| `data/` | Daten- und Konfigurationsdateien ([CONFIG.md](CONFIG.md)) |
| `android/` | Android-Port ([ANDROID.md](ANDROID.md)) |
| `efi/` | UEFI-Port ([UEFI.md](UEFI.md)) |
| `doc/` | diese Dokumentation, `Strength.ods` |
| `.github/workflows/` | CI: `desktop.yml`, `android.yml`, `uefi.yml` |

## 4. Wo stehen die fest eingebauten („hard-coded“) Werte?

Alles, was Spielbalance ist, steht in `data/*.dat` und `superpanoptycus.conf`. Im Quelltext stehen nur Strukturgrößen und Konstanten:

| Wert | Ort |
|---|---|
| `MAX_HEROES 16`, `MAX_MONSTERS 4096`, `MAX_PROJECTILES 2048`, `MAX_WAYPOINTS 64`, `MAX_INV 168`, `MAX_STAGES 256`, `MAX_TEMPLATES 32`, `MAX_FLOATTEXT 160`, `LAYOUT_COUNT 4` (Raster-Anordnungen), `FPS 60`, `HERO_MAX_LEVEL`, `PLAYER_MAX_LEVEL 100`, `SKILLS_PER_CLASS 6`, Monster-/Projektil-Typen | `core.h` |
| `TIER_COUNT 6`, `CLASS_COUNT 7`, Kategorien (inkl. `CAT_STONE`, `CAT_SCROLL`), `STACK_MAX`, `POTION_FULL`, Item-Level (`ITEM_MAX_LEVEL 21`), `SLOTS_PER_CLASS 24`, Potion-/Material-Arten | `items.h` |
| Ausrüstungsplätze `EQ_*` (14) | `core.h` |
| `HERO_RADIUS 26`, `MAT_STACK_MAX 9999`, `MAX_FX` und alle KI-Zahlen (Aufmerksamkeit, Abklingzeiten der Monster, Ausweichwinkel, Stuck-Zeiten) | `sim.c` |
| **Skills** (Name, Freischalt-Level, Art, Mana, Abklingzeit, Radius …) | `data.c`, Tabelle `SkillDefs` |
| Namen der Waffen, Rüstungssätze, Klassenbeschreibungen, Material-/Trank-Namen, Material-Namen | `items.c` |
| Raumhöhe (`CH`), Kachelgröße (`MG_TILE`), Kartenaufbau, Themen/Farben der Karten | `mapgen.c`, `mapgen.h` |
| `MAP_GRID 102400`, `MAPGEN_MAX_LAYOUTS 32`, `MAPGEN_MAX_WAY`, `MAPGEN_MAX_SPAWN`, `MAPGEN_VARIANTS 10` | `mapgen.h` |
| `HERO_UNLOCK_MAX 15`, Konfigurationsschlüssel (`CFG_LIST`) | `config.h` |
| Fenstertitel, Start-Fenstergröße (Rückfall) | `main.c` |
| Farben der Oberfläche (`COL_*`), `INV_COLS`/`INV_SIZE`, `CELL_W`/`CELL_H` (Raster) | `ui.c`, `screens.c` |
| Spielstand-Kennung `SAVE_MAGIC` | `game.c` |
| Schrittweite der Einstellungen (`DefaultStep`) | `config.c` |

## 5. Wie finde ich mich zurecht?

* **Etwas im Spiel ändern?** Zuerst in `data/*.dat` und `superpanoptycus.conf` nachsehen ([CONFIG.md](CONFIG.md)); die Schlüsselnamen
  sagen, was sie tun (`monster_hp_factor`, `chest_item_percent` …). Mit `grep -n "cfg.schlüssel" *.c` finden Sie die Stelle im Code.
* **Neue Konfigurationseinstellung:** Zeile in `CFG_LIST` (`config.h`) + Eintrag in `data/superpanoptycus.default.conf`.
* **Neuer Skill:** Zeile in `SkillDefs` (`data.c`); Einsatzregel für den Autopiloten in `HeroAISkills` (`sim.c`); Effekt in `HeroUseSkill`.
* **Neue Taste/Bedienung:** `HandleKey` in `game.c`, Reiter-Tasten in `screens.c`.
* **Neue Ansicht/Schaltfläche:** `screens.c` (Bausteine `UiButton`, `UiPanel`, `UiNumField` … aus `ui.c`).
* **Neues Monster:** `data/monsters.dat` (Werte) + `MONSTER_*` in `core.h` + Verhalten in `MonsterUpdate` (`sim.c`) + Grafik in `render.c`/`gfx.c`.
* **Neue Karte:** `[layout]` in `data/maps.dat` (mit `--mapview` entwerfen), ggf. `[chapter]`; siehe [MAPGEN.md](MAPGEN.md).
* **Items als Strings:** Ein `Item` ist `char id[32]` (z. B. `sword_normal_25`, `ring_life_rare`, `stone_armor_magic`, `scroll_luck`; Format `<typ>_<tier>[_<mindestlevel>]`, Kleinbuchstaben) plus `unsigned short value` (Ausrüstung: Item-Level; Trank: Ladung 0–65535; Material/Stein/Schriftrolle: Stapelgröße). Zur Laufzeit schlägt `ItemDefOf()` die ID in einer Registry (Hash-Tabelle, `RegistryBuild()` am Ende von `LoadItemConfigs`) nach; die Makros `ICAT/ITIER/IKIND/IIDX` lesen daraus. Unbekannte IDs bleiben im Spielstand erhalten, sind aber wirkungslos. Waffenwörter: sword/shield, staff/ball, bow/quiver, axe/hatchet, knife/dagger, totem/dreamcatcher, scepter/book.
* **Spielstandformat:** (aktuell `PAN7`; ältere Spielstände werden nicht mehr gelesen)  `Player` und `Hero` in `core.h` werden 1:1 gespeichert; bei Änderungen `SAVE_MAGIC` und die Lade-Umrechnung
  in `game.c` anpassen; `tools/savegame-parser.c` passt sich per `offsetof` selbst an.
* **Stil:** Kommentare und Meldungen sind Deutsch; Funktionsnamen `PascalCase`, Dateivariablen `camelCase`/`gName`; keine Header für
  die Unity-Abschnitte. Plattformspezifisches nur hinter `#ifdef __ANDROID__` bzw. `#ifdef SUPERPANOPTYCUS_UEFI`.
* **Wo hakt es?** `SUPERPANOPTYCUS_FPS=1` (Leistung), `SUPERPANOPTYCUS_SIM=n` (Simulation ohne Fenster), `SUPERPANOPTYCUS_SELFTEST=1` (prüft Shop, Verstärkung, Schriftrollen; Ausgabe `SELFTEST OK`), `SUPERPANOPTYCUS_SHOT=n` (Screenshot),
  `--debug` ([CONFIG.md](CONFIG.md)).

## 6. Threads

* **Kartengenerator:** Worker + Vorbereitungs-Thread ([MAPGEN.md](MAPGEN.md)).
* **Software-Renderer:** Streifen-Threads ([RENDERING.md](RENDERING.md)).
* Die Spiellogik selbst läuft ausschließlich im **Hauptthread**.
