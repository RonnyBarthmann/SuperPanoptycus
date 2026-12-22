# Software-Rendering

Dateien: `sdl_wrapper_sw.h` / `sdl_wrapper_sw.c` (der Renderer), `sdl_wrapper.c` (Hardware-Pfad und Weiche),
`sdl_wrapper.h` (die Schnittstelle, die das Spiel kennt), `tests/test_sw.c` (Vergleichstest).

## 1. Was ist das?

Das Spiel zeichnet **nie direkt mit SDL**, sondern nur über den *SDL-Wrapper* (`sdl_wrapper.h`: `DrawImage`,
`DrawImageRotated`, `DrawImageScreen`, `FillRect`, `DrawLine`, `CreateImage` …). Der **Software-Renderer** ist ein
**Drop-in-Ersatz** für den Hardware-Teil dieses Wrappers: Jede öffentliche Funktion hat ein Gegenstück `SW_*` mit gleicher
Bedeutung. In `sdl_wrapper.c` entscheidet ein einziges Flag (`gSw`), welcher Pfad läuft:

```
Spiel (game.c, render.c, ui.c …)
        │   nur sdl_wrapper.h
        ▼
sdl_wrapper.c ──gSw=0──► SDL_Renderer (GPU)
        │
        └──gSw=1──► sdl_wrapper_sw.c ──► SDL-Fensteroberfläche  oder  X11/MIT-SHM direkt  oder  UEFI-Framebuffer
```

Die Spiellogik merkt nichts davon; die einzige Änderung an der Schnittstelle ist der Parameter `software` in
`SDL_Wrapper_Init(w, h, title, software)`. Wozu das Ganze? Das Spiel läuft damit **ohne Grafikkarte, ohne OpenGL/Vulkan-Treiber**,
auf Servern, in virtuellen Maschinen, per X11-Weiterleitung – und **ohne Betriebssystem** im UEFI-Port ([UEFI.md](UEFI.md)).

## 2. Wann wird er benutzt?

* Start mit `--software`,
* Umgebungsvariable `SUPERPANOPTYCUS_SOFTWARE_RENDERING=1`,
* `force_software = 1` in `superpanoptycus.conf`,
* automatisch, wenn die Hardware-Initialisierung fehlschlägt (Meldung auf stderr),
* **immer** im UEFI-Port.

Lässt sich SDL gar nicht initialisieren (kein Videotreiber), öffnet der Renderer das Fenster **direkt über X11**
(`libX11` und `libXext` werden erst zur Laufzeit per `dlopen` geladen; nichts wird dazugelinkt; MIT-SHM wenn möglich,
`SUPERPANOPTYCUS_NOSHM=1` schaltet es ab). Nicht zu verwechseln: `SUPERPANOPTYCUS_SOFTWARE=1` schaltet den *Software-Modus von SDL selbst*
ein – das ist nur für Tests und etwa 10× langsamer.

## 3. Auslegung: Geschwindigkeit vor Optik

* **Nearest-Neighbor** überall (keine Filterung), Abtastung in der Texel-Mitte wie SDL.
* Die Renderauflösung wird **nicht** heimlich verkleinert; dafür gibt es `render_height`.
* Sehr große Bilder (`LoadImageGpu`, z. B. Karten) werden auf höchstens 4096 × 4096 Pixel verkleinert.
* Alle Optimierungen bleiben **in dieser einen Datei**; Spiel und Hardware-Pfad bleiben unberührt.

## 4. Die Tricks

1. **Ein Pixelformat:** `uint32` = `0xAARRGGBB`, die native Reihenfolge von X11 und SDL-Fensteroberflächen – keine Umrechnung beim Anzeigen.
2. **SWAR-Blending:** Alpha-Mischung für **alle vier Kanäle gleichzeitig** mit nur zwei Multiplikationen auf 64-Bit-Registern
   (Rot/Blau und Alpha/Grün jeweils in einem Wort), ohne Division (`D255`-Näherung).
3. **Je Zeichenart eine eigene Schleife** (`M_TC`, `M_TA`, `M_OP`, `M_SC`: Kopie mit Tönung, Alpha, deckend, Screen). Die Variante
   wird als **Konstante** in `always_inline`-Funktionen übergeben (`M_CASES`), der Compiler erzeugt neun spezialisierte Schleifen ohne
   Verzweigung im Innern. Die Datei erzwingt dazu `#pragma GCC optimize("O3")`, auch wenn das Makefile ohne `-O` baut.
4. **Deckende Bilder ohne Alpha-Test:** Beim Laden wird je Bild gemerkt, ob alle Pixel Alpha 255 haben (`opaque`); solche Bilder werden
   zeilenweise **kopiert** (`memcpy`). Beim Skalieren mit ganzzahligem Faktor werden Zeilen **dupliziert** statt neu berechnet.
5. **Festkomma (16.16)** für Skalierung und Drehung; bei Drehung (`AffineBlit`) wird **je Zeile der sichtbare Bereich vorab bestimmt**
   (Span-Clipping), es werden also keine Pixel außerhalb von Bild und Ziel angefasst.
6. **Clip-Rechtecke je Ziel**, wie bei SDL.
7. **Fensterpuffer = Zeichenfläche:** Bei X11/SHM ist der X-Bildspeicher selbst das Ziel – keine Kopie beim Anzeigen.
8. **Dirty-Tracking** für die Threads (siehe unten) und kein Neuanlegen von Puffern pro Bild.

## 5. Streifen-Threads (`sw_threads`)

Der Renderer kann die Zeichenbefehle eines Frames **sammeln** und das Bild dann **in horizontalen Streifen** auf mehrere
Arbeits-Threads verteilen.

* Befehle (`Cmd`: skaliertes Bild, gedrehtes Bild, Rechteck, Linie, Punkt) werden mit Ziel, Clip, Tönung und betroffenen Zeilen
  (`ymin..ymax`) in eine Liste geschrieben.
* Am Frameende (und vor jedem Lesen aus einem Bild, siehe unten) läuft `Flush()`: Alle Threads holen sich Streifen
  (`nbands = min(4 × Threads, 64)`, per atomarem Zähler) und führen **jeden Befehl nur für ihren Streifen** aus. Befehle, die den
  Streifen nicht berühren, werden sofort übersprungen.
* Weil jedes Pixel genau von einem Thread beschrieben wird und die Reihenfolge der Befehle je Streifen erhalten bleibt, ist das
  Ergebnis **Pixel für Pixel identisch** zum Ein-Thread-Modus (geprüft bei 0, 1, 2, 4, 8 Threads).
* **Barriere:** Wird aus einem Bild gelesen (z. B. Bild als Quelle, das gerade Ziel war), muss es zuerst fertig gezeichnet sein –
  dafür markiert jedes Ziel mit ausstehenden Befehlen `dirty`.
* Der **Hauptthread verteilt nur** (Spiellogik, Befehle aufzeichnen) und wartet am Ende auf die Streifen; es gibt bewusst keine
  überlappenden Frames.

| `sw_threads` | Wirkung |
|---|---|
| `0` | aus: Sofort-Modus, kein Overhead |
| `-1` (Standard) | halbe Anzahl der System-Threads (unter 2 → Sofort-Modus) |
| `n ≥ 1` | feste Anzahl Arbeits-Threads (auch `1` = ein Arbeits-Thread) |

`SUPERPANOPTYCUS_SW_THREADS=n` überschreibt die Einstellung (zum Messen).

**Messungen** (Ryzen 5900X, 12 Kerne/24 Threads, Tempel mit vielen Projektilen): Raster-Ansicht 1280×720: 0 Threads 3,9 fps →
12 Threads 25 fps; Vollbild 1280×720: 18 → 105 fps; Vollbild 3840×2160: 12 → 40 fps. Mehr als etwa 12 Threads bringen nichts mehr.
Auf einer 2-Kern-Maschine (1080p intern): 90 fps (0/1 Thread) → 115 fps (2/4 Threads). Gegenüber dem Software-Modus von SDL ist
der Renderer typisch rund **10× schneller**.

## 6. Rolle im UEFI-Port

Im UEFI-Port ([UEFI.md](UEFI.md)) gibt es **keine** SDL-Bibliothek. Der Renderer ist dort die *einzige* Zeichenquelle:
`efi/sdl_wrapper_efi.c` ersetzt `sdl_wrapper.c` und reicht alles an `sdl_wrapper_sw.c` durch; der Renderer zeichnet in einen
Schattenpuffer, den `efi_gfx.c` in den GOP-Framebuffer kopiert. Die Streifen-Threads laufen auf den **Hilfsprozessoren** (APs).
Die wenigen Stellen mit `#ifdef SUPERPANOPTYCUS_UEFI` in `sdl_wrapper_sw.c` betreffen die Fensteroberfläche und Zeitfunktionen.

## 7. Testen

* `make test-view` baut `tests/test_view.c` gegen den Wrapper (Zwei-Finger-Zoom, ohne Display).
* `tests/test_sw.c` zeichnet eine Testszene (Skalieren, Tönung, Alpha, Drehung, Screen, Linien, Clip) und speichert sie als BMP;
  einmal mit `0` (SDL-Renderer, `SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1`) und einmal mit `1` (dieser Renderer) gestartet
  lassen sich die Bilder vergleichen: `test_sw <0|1> bild.png ausgabe.bmp` (von Hand bauen, kein Make-Ziel).
* Ohne Fenster laufen alle Tests mit `SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1`.
