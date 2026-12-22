# SuperPanoptycus – Sonstiges: Test-Haken, Tastenkürzel, Entwicklerwerkzeuge

Kurzbeschreibungen von Dingen, die sonst nirgends stehen. Die Umgebungsvariablen für Anwender und Tests stehen in
[CONFIG.md](CONFIG.md), die Kommandozeilenparameter in der [README](../README.md).

## 1. Eingebauter Selbsttest

`SUPERPANOPTYCUS_SELFTEST=1 ./superpanoptycus` (mit `SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1` ohne Display) prüft ohne Oberfläche
Shop (Kauflimits, kein freier Platz), Schriftrollen (Endzeiten, Wirkung), Verstärkung sowie Herstellen und Zerlegen
und gibt am Ende `SELFTEST OK` oder je Fehler eine `FAIL:`-Zeile aus (Code in `game.c`, Makro `T(...)`). Er schreibt keinen Spielstand.

## 2. Weitere Test-Haken (Umgebungsvariablen)

| Variable | Wirkung |
|---|---|
| `SUPERPANOPTYCUS_SCREEN=…` | Startansicht: `hero` (Vollbild), `m<n>` (Menü-Reiter n), `grid4` (4×4-Raster, nur mit `--debug`), `god` (God-View, nur mit `--debug`) |
| `SUPERPANOPTYCUS_DEBUG=1` | Entwicklermodus (wie `--debug`) |
| `SUPERPANOPTYCUS_DEBUGKEYS=abc` | schaltet den Entwicklermodus ein und spielt die Zeichen wie Tastendrücke ab, sobald `SUPERPANOPTYCUS_SCREEN` gesetzt ist; in der God-View z. B. `+` (hineinzoomen), `-`, `0` (alles zeigen), `h` (nächster Held) |
| `SUPERPANOPTYCUS_TEST_ZOOM="zoom,u0,v0"` | Startzoom und -ausschnitt der Heldenansicht |
| `SUPERPANOPTYCUS_EDDEMO=1` | Editor: füllt das Inventar mit je einem Beispiel pro Stufe und Art (für Screenshots) |
| `SUPERPANOPTYCUS_EDTEST=write` / `read` | Editor ohne Fenster: `write` schreibt einen Testspielstand, `read` liest ihn und druckt die Kernwerte (Roundtrip-Test) |
| `SUPERPANOPTYCUS_EDVIEW=n`, `SUPERPANOPTYCUS_EDSEL=art,held,index` | Editor: Startansicht bzw. markierter Slot (für Screenshots) |

Typischer Screenshot-Aufruf (Software-Renderer, ohne Display):
`SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1 SUPERPANOPTYCUS_SCREEN=m3 SUPERPANOPTYCUS_SHOT=200 SUPERPANOPTYCUS_SHOT_FILE=out.bmp ./superpanoptycus`
(`SUPERPANOPTYCUS_SHOT=n` = Bild im Engine-Schritt n). Läuft ein Test aus dem Verzeichnis des Repositorys, schreibt er `data/superpanoptycus.dat`;
die Datei danach löschen (sie ist ohnehin in `.gitignore`).

## 3. Tastenkürzel ohne Oberfläche

Alle Tastenkürzel (Spielansichten, Inventar, Zerlegen mit `z`/`s`) stehen im [Handbuch](MANUAL.md). Zusätzlich gilt:

* **F1** gedrückt halten (oder `SUPERPANOPTYCUS_HELP=1`): Skill-Hilfe mit allen Icons, Namen, Freischalt-Leveln und Beschreibungen.
* **Debug-Tasten** `u` (alle Karten freischalten), `k` (+1 Mio. Gold, Material, +5 Spieler-Level), `l` (Level-Up des aktiven Helden),
  `0` (Karten neu starten): nur im Entwicklermodus (`--debug`, `debug = 1`, `SUPERPANOPTYCUS_DEBUG=1` oder gesetztes `SUPERPANOPTYCUS_DEBUGKEYS`).

## 4. Testprogramme in `tests/`

| Datei | Zweck | Aufruf |
|---|---|---|
| `test_items.c` | Item-Strings, Verstärkung, Tabellen | `make test-items` |
| `test_view.c` | Zwei-Finger-Zoom (Wrapper + `view.h`) | `make test-view` |
| `test_mapgen.c` | Chunk-Verwaltung: Threads, Kollision, Speicherbegrenzung | `make test-mapgen` (mit `-fsanitize=thread` baubar, um Datenrennen zu suchen) |
| `mapgen_preview.c` | erzeugt Layout und Chunks, schreibt PPM-Dateien | `make mapgen-preview`, dann `tests/bin/mapgen_preview STIL VARIANTE SEED PRAEFIX` |
| `test_export.c` | kleine Karte in allen Ansichten als PNG | von Hand bauen, Aufruf `test_export Ordner` (Kopfkommentar der Datei) |
| `test_sw.c` | Vergleich Software-Renderer / SDL-Renderer ([RENDERING.md](RENDERING.md)) | von Hand bauen, `test_sw <0\|1> bild.png ausgabe.bmp` |

## 5. Entwicklerwerkzeuge

* `savegame-parser` (`tools/savegame-parser.c`, `make savegame-parser`): liest einen Spielstand und schreibt Adresse, Bytes und Deutung je
  Feld; die Adressen stammen per `offsetof` aus `core.h` und passen sich Formatänderungen automatisch an ([COMPILE.md](COMPILE.md)).
* `--dumpmaps [Ordner]` und `--mapview`: Kartenwerkzeuge, siehe [MAPGEN.md](MAPGEN.md) (nicht auf Android).
* `SUPERPANOPTYCUS_SHOPCONFIRM=n`: öffnet im Shop-Reiter (`SUPERPANOPTYCUS_SCREEN=m3`) sofort die Kauf-Zusammenfassung des Angebots Nr. n (für Screenshots).
* `SUPERPANOPTYCUS_GFXDUMP=ordner`: legt jede erzeugte Grafik als `gNN.ppm` ab.
* `SUPERPANOPTYCUS_OFFCATCH=s`: holt beim Start sofort `s` Sekunden Offline-Zeit nach (Zusammenfassung wie beim Klick auf die Uhr).
* `SUPERPANOPTYCUS_OFFTEST=Heldenlevel,Karte,Sekunden`: spielt einen Helden voll durch und vergleicht das Ergebnis mit `OfflineEstimate` (Kills, Gold, EXP, Kisten); dient zum Eichen der `OFF_*`-Konstanten am Ende von `sim.c`.

## 6. Bekannte Eigenheiten

* **UEFI:** `sscanf` und der PNG-Export sind nur Platzhalter ([UEFI.md](UEFI.md)); Konfigurationsdateien dürfen dort nicht über `sscanf`
  gelesen werden (der Shop-Parser verwendet deshalb `atoi`).
* **Android:** Der Prozess kann den Neustart der App überleben; das Spiel setzt deshalb beim Start alle Laufzeitdaten zurück und beendet
  den Prozess am Ende von `main` mit `exit(0)`. Spielstände sind zwischen unterschiedlichen ABIs nicht austauschbar ([ANDROID.md](ANDROID.md)).
