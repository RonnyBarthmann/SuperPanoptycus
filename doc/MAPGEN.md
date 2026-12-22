# Kartengenerator (MapGen)

Quellen: `mapgen.c` / `mapgen.h` (Generator und Chunk-Verwaltung), `raster.c` / `raster.h` (kleiner
Software-Rasterizer mit Kantenglättung), `maps.c` (Chunks zeichnen, Kollision abfragen), `data.c`
(liest `data/maps.dat`), `livemap.c` (Vorschau-Werkzeug), `export.c` / `pngout.c` (PNG-Ausgabe).

## 1. Überblick

* Karten werden **zur Laufzeit** erzeugt. Es gibt keine vorgerenderten Karten-Bilder.
* Eine Karte = **Layout** (Sidescroller-Karte aus Kacheln, Parameter im Block `[layout]` in `data/maps.dat`) × **Variante**
  (Gestaltung 1–10: Kapitel 1 friedlich … Kapitel 10 Endzeit; Tempel und Ruinen werden mit der Nummer dunkler).
* Jeder Karte gehört ein fester Platz in einer riesigen virtuellen Welt: Layout *n*, Variante *v* liegt bei
  `(n · MAP_GRID, v · MAP_GRID)` mit `MAP_GRID = 102400` Pixeln (100 Pixel = 1 m).
* Die Welt ist in **Chunks** (Kartenstücke, `map_chunk_size`, Standard 512 × 512 px, Zweierpotenz 128–4096) geteilt.
* **Alles ist eine reine Funktion der Koordinaten.** Grafik und Overlay eines Pixels hängen nur von
  (Layout, Seed, Variante, x, y) ab. Deshalb passen Chunks nahtlos zusammen, ohne dass Nachbarn bekannt sein
  müssen, und sie können in beliebiger Reihenfolge und in beliebigen Threads entstehen.

## 2. Der `[layout]`-Block

Jedes Layout steht in `data/maps.dat` (der Kopf der Datei beschreibt dieselben Schlüssel):

```
[layout]
name = Grenzpfad          # nur zur Orientierung
style = field             # field | temple | ruins
width = 24576             # Größe der Karte in Pixeln (Breite >= 4096, Höhe >= 2048, max. 101888)
height = 4096
seed = 1001               # Startwert des Zufalls: anderer Wert = andere Karte
spacing = 768             # Breite eines Raums in Pixeln (>= 512)
spine_nodes = 44          # Länge des Hauptwegs Start -> Boss in Räumen
branches = 18             # Zahl der Abzweige
branch_min = 2            # Länge der Abzweige in Räumen (min/max)
branch_max = 5
monsters = 108            # normale Monster (mal monster_density aus superpanoptycus.conf)
minibosses = 2            # Zwischenbosse
secrets = 6               # Geheimräume (0 = automatisch)
tour_branches = 1         # 1 = Autopilot läuft auch alle Abzweige ab, 0 = nur Hauptweg
plazas = 8                # hohe Hallen mit Galerie
```

* `style = field` : Geschichts-Karten. **Ein Kapitel besteht aus allen `field`-Layouts in der Reihenfolge der
  Datei** (10 field-Layouts = 10 Karten je Kapitel; ihr Monster-Level wächst linear von `level_first` bis `level_last`).
* `style = temple` / `ruins`: Es zählt jeweils das **erste** Layout dieser Art; alle Tempel (bzw. Ruinen) nutzen es,
  nur mit anderer Variante (Nummer) und anderem Level.
* Insgesamt höchstens `MAPGEN_MAX_LAYOUTS = 32` Layouts, `MAPGEN_MAX_WAY = 6000` Wegknoten und `MAPGEN_MAX_SPAWN = 4000`
  Monsterpunkte je Layout (Konstanten in `mapgen.h`).
* Die Blöcke `[chapter]`, `[temple]`, `[ruins]` legen Namen, Level, Gruppengröße (`party`), Variante (`variant`) und die
  Freischaltung (`after_chapter`) fest; siehe Kopf der Datei und [MANUAL.md](MANUAL.md).

### Seed

Der Seed gehört **zum Layout** (`seed` im Block), nicht zum Spielstand. Dasselbe Layout sieht deshalb bei jedem Spieler
und bei jedem Start gleich aus. Mit dem Seed ändern Sie das Wegenetz; die Gestaltung (Boden, Häuser, Bäume …) kommt
zusätzlich aus Variante und Position. (Der Umgebungswert `SUPERPANOPTYCUS_SEED` setzt nur `srand()` für Zufallsereignisse
im Spiel – Kisten, Treffer – nicht die Karte.)

## 3. Kachelraster und Räume

Die Karte ist ein Raster aus **Kacheln** (`MG_TILE` = 64 px). Arten (`mapgen.h`):

| Kachel | Bedeutung |
|---|---|
| `MT_SOLID` | Fels/Mauer |
| `MT_AIR` | frei |
| `MT_LADDER`, `MT_ROPE` | Leiter, Seil (klettern; das obere Ende trägt wie ein Boden) |
| `MT_PLATFORM` | dünne Plattform: von unten durchspringbar, man kann sich hindurchfallen lassen |
| `MT_SECRET` | sieht im Overlay wie Fels aus, ist aber begehbar (Geheimraum) |

Darüber liegt ein Raster aus **Räumen** (Breite `spacing`, Höhe 6 Kacheln = 5 Luft + 1 Boden). Jede Raumzeile ist eine Etage.

1. **Hauptweg** (`spine_nodes`): zufälliger Weg ohne Selbstberührung von der linken zur rechten Kante, mit Auf- und Abstiegen.
   Waagerecht verbinden Durchgänge die Räume, senkrecht Leitern oder Seile.
2. **Abzweige** (`branches`, Länge `branch_min..branch_max`); an manchen Enden stehen Zwischenbosse.
3. **Freier Himmel:** Bei `field` und `ruins` ist die oberste Etage nach oben offen (Himmel, Hügel, Bäume).
4. **Hallen** (`plazas`): doppelt hohe Räume mit Galerie und Leiter.
5. **Geheimräume** (`secrets`): neben einem Raum, hinter einer Scheinwand, mit zwei Kistenplätzen.
6. **Ausstattung:** Plattformen, Steinstufen, Tropfsteine.

Die Räume bilden einen **Wegbaum** (`parent`, `kind`: 0 Hauptweg, 1 Abzweig), dem der Autopilot folgt. Außerdem liefert das
Layout Monsterplätze (normal / Zwischenboss / Boss) und **Kistenplätze**. Es wird beim Start einmal gebaut
(`MapgenBuildLayout`) und ist danach unveränderlich. `make test-nav` prüft für alle Layouts aus `maps.dat`, dass alles
erreichbar ist und es von jeder Stelle einen Rückweg gibt.

**Kollision** wird direkt aus dem Kachelraster gelesen (`MapgenTileAt`, `MapgenCollision`) und hängt nicht von den
Grafik-Chunks ab.

## 4. Chunk-Rendering (`RenderCore`)

Ein Chunk liefert Boden und Overlay (RGBA), für den Export auch die Kollision.

1. **Boden-Ebene:** Fels bzw. Mauerwerk mit begehbarer Oberkante (Farben des Themas), Hintergrund (Himmel, Höhle oder Wand),
   dann je Kachel Leitern, Seile, Plattformen und Dekoration (Bäume, Fackeln, Fenster, Kristalle, Fässer).
2. **Overlay** (liegt über Helden und Monstern): Gras, Büsche, Säulen im Vordergrund, Ranken und die **Scheinwände** der
   Geheimräume. Steht ein Held in einem Geheimraum, zeichnet `render.c` Inhalt und Held durchscheinend darüber.

Jede Kachel würfelt ihre Dekoration aus einem Hash (Layout, Seed, Kachel); ein Chunk zeichnet auch die Nachbarkacheln mit,
deren Dekoration hineinragt. Die Farbschemata (`Theme`) sind die des Originalspiels.

## 5. Chunk-Verwaltung (Threads)

```
Hauptthread ── MapgenGetChunk(cx,cy,create) ──► Hash-Tabelle (4096 Buckets)
      │  Enqueue                                    ▲
      ▼                                             │ Upload ≤ 3 Chunks/Frame (MapgenFrame)
 Anfrageliste ──► PreGen-Thread ──► Kollisions-Queue (Vorrang) ─┐
                                └─► Grafik-Queue ───────────────┴─► Worker-Threads (map_workers)
```

* **Threads:** `map_workers` (Konfiguration): 0 = automatisch (Kerne − 1), −1 = keine Threads (alles synchron im
  Hauptthread). Dazu kommt ein Vorbereitungs-Thread, der die Anfragen sortiert.
* **Zustände je Chunk:** 0 Dummy (alles blockiert), 1 Kollision fertig, 2 Grafik fertig. Dummy-Chunks halten Helden
  zurück, bis die echte Kollision da ist; `MapgenCollision` erzeugt notfalls **synchron** im Aufrufer, damit ein Held nie
  auf eine Lücke läuft.
* **Synchronisation:** ein Mutex + eine Condition-Variable; die Chunk-Felder `state`, `jobs`, `claim`, `useStamp` sind atomar.
  `claim` (Compare-and-Swap) sorgt dafür, dass die Kollision genau einmal erzeugt wird. Hash-Tabelle und Freigabe nur im
  Hauptthread; Worker sehen nur Chunks mit `jobs > 0`, die nicht freigegeben werden.
* **Speicher:** `map_memory_mb` (0 = automatisch: ¼ des freien RAM, 128–2048 MB). Über dem Limit oder nach
  `map_timeout_seconds` ohne Benutzung wird der am längsten unbenutzte Chunk ohne laufende Jobs verworfen (LRU).
  Fertige Grafik wird als Textur gehalten; der Pixelpuffer wird nach dem Upload freigegeben. Nie erzeugte Platzhalter-Chunks
  verschwinden nach 10 s. Das Aufräumen durchsucht die Tabelle einmal je Durchgang (höchstens 64 Chunks pro Durchgang).
* **Veraltete Anfragen:** Ein Grafikauftrag ist veraltet, wenn sein Chunk im letzten vollständigen Bild nicht angefordert wurde
  (`useStamp` älter als der vorletzte `MapgenFrame`-Aufruf). Der Hauptthread streicht sie jedes Bild aus der Warteschlange, Worker und
  Vorbereitungs-Thread überspringen sie; so ist nach einem Ansichtswechsel (z. B. God-View → Vollbild) sofort Platz für die neuen Chunks.
* **Fertigliste:** Fertige Grafiken trägt der Worker unter dem Mutex in eine Liste ein (`inUpl = 1`, solange sie darin stehen wird der
  Chunk nicht freigegeben); der Hauptthread wählt den Upload nur daraus. Chunks, die 3 s nicht benutzt wurden, fallen heraus und kommen
  bei erneutem Bedarf über `MapgenGetChunk` zurück.
* **Priorität:** Jede Ansicht meldet je Bild ihre Mitte als *Interessenspunkt* (`MapgenInterestAdd`); Aufträge und der
  Upload (3 Chunks/Frame) werden nach Abstand zum nächsten Interessenspunkt sortiert. Die Kollisions-Queue hat Vorrang
  vor der Grafik-Queue (Helden dürfen nicht durch Wände laufen).
* **Vorausschau** (`mapgen_lookahead`, Sekunden, Standard 1, 0 = aus): zusätzlich zur Heldenposition wird die
  voraussichtliche Position gemeldet (`HeroFuturePos`: Autopilot entlang des Wegbaums, manuell in Richtung Laufziel).
  Dort entstehen Chunks zuerst – wichtig mit Flügeln und Tempo-Tränken.
* **Offline-Fortschritt** schaltet mit `MapgenSetSync(1)` auf synchrone Kollision um: Fehlende Chunks werden sofort erzeugt.

Wichtige Schnittstellen (`mapgen.h`): `MapgenBuildLayout/FreeLayout/LayoutInfo/LayoutTree`, `MapgenRegister`,
`MapgenStart/Stop/Frame`, `MapgenGetChunk`, `MapgenCollision`, `MapgenEnsureCollision`, `MapgenRenderChunk`
(synchron, für Werkzeuge und Tests), `MapgenTileAt`, `MapgenLayoutGrid`, `MapgenNodeAt`, `MapgenOverview`.

## 6. Werkzeuge

### `--mapview` (Alias `--livemap`)

`./superpanoptycus --mapview` öffnet eine **Live-Vorschau** für das Layout-Design (`livemap.c`, nur Desktop):

* links die **komplette Karte** (immer eingepasst), rechts alle `[layout]`-Parameter als Zahlenfelder,
* Auswahl der **Variation** (1–10) und der **Ansicht**: Map, Overlay, Collision Map, Map mit Overlay, Markers, Map mit Marker,
* die Karte entsteht mit der normalen Chunk-Verwaltung (Threads); jedes fertige Stück wird sofort auf eine Vorschau-Leinwand
  (≤ 2048 px) verkleinert. Ändert sich ein Wert, wird neu gestartet; die Leinwand wird Stück für Stück überschrieben,
* **export** speichert ein PNG in Originalgröße (Overlay/Markers mit Transparenz), **dump** gibt den fertigen `[layout]`-Block
  auf stdout aus und speichert ihn; Dateiname jeweils `YYYYMMDD_HHmmss`. So übernehmen Sie ein gelungenes Layout in `maps.dat`.

### `--dumpmaps [Ordner]`

Rendert alle Layouts in allen Variationen (Map mit Overlay) ohne Fenster als `Nr_Layout - Nr_Kapitel.png`; Fortschritt im Terminal.

### Tests und Vorschau-Bilder

* `make test-mapgen` – Chunk-Verwaltung (Threads, Speichergrenze, Nahtlosigkeit).
* `make mapgen-preview`, danach `tests/bin/mapgen_preview STIL VARIANTE SEED PRÄFIX` (STIL 0 Feld, 1 Tempel, 2 Ruinen) –
  schreibt PPM-Bilder.
* `SUPERPANOPTYCUS_GFXDUMP=<Ordner>` speichert alle erzeugten Grafiken (Helden, Monster, Symbole) als `.ppm`.

## 7. Ideen / offene Punkte

* **Grobe Vorschau-Chunks:** zuerst eine verkleinerte Fassung (¼ Auflösung, ~16× schneller), Overlay später – das Sichtfeld wäre
  sofort gefüllt, wenn auch unscharf.
* **Messung** der „zu spät“ erzeugten Chunks bei Flügeln, bevor weiter optimiert wird.
* Ein eigener Prioritäts-Thread ist *nicht* sinnvoll: Er bräuchte dieselbe Sperre und sortiert Listen, die sich gleichzeitig
  ändern; die Auswahl beim Entnehmen unter dem vorhandenen Mutex ist einfacher und liefert dieselbe Reihenfolge.
