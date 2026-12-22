# Savegame-Editor

Der Editor ist Teil des Spiels (`editor.c`, wird von `game.c` eingebunden) und bearbeitet den Spielstand `superpanoptycus.dat`
mit denselben UI-Bausteinen wie das Spiel (`ui.c`). Er ist ein Hilfsmittel zum Testen, Reparieren und Experimentieren.

## Starten

```
./superpanoptycus --editor                 # normaler Spielstand
./superpanoptycus --editor --local         # Spielstand im Ordner data/
./superpanoptycus --editor --touch         # Touch-Bedienung (siehe unten), auch am Desktop nutzbar
```

* Auf Android: App-Symbol lange drücken → **Savegame-Editor** (`EditorActivity`, entspricht `--editor --touch`); siehe [ANDROID.md](ANDROID.md).
* Das **Spiel sollte währenddessen nicht laufen**: Es überschreibt den Spielstand regelmäßig (Autospeichern).
* Der Editor speichert **nur**, wenn Sie *Speichern* oder *Speichern & Beenden* drücken. *Beenden* verwirft ungespeicherte Änderungen.
* Vor dem **ersten** Speichern entsteht eine Sicherung `superpanoptycus.dat.bak` neben dem Spielstand (einmal je Editor-Sitzung).
* Beim Speichern werden alle Werte auf gültige Bereiche gebracht (Level 1–100, Item-Werte, Partner, Skills, Anordnungen …;
  `EdSanitize`), Leben und Mana der Helden werden neu berechnet und auf Maximum gesetzt.
* Eine kleine Meldung („Gespeichert …“) bestätigt das Speichern.

## Aufbau der Oberfläche

Es gibt **vier Ansichten**. Die beiden Hauptansichten wechseln Sie in der Kopfleiste, die beiden Daten-Ansichten öffnen Sie über
ein Symbol und verlassen sie mit **Zurück**.

```
┌ Kopfleiste: [Helden] [Spieler] [Zeit]   Savegame-Editor        [Speichern] [Speichern & Beenden] [Beenden] ┐
│                                                                                                     │
│  linke Seite: Slots der Ansicht                                  │  rechts: Editor-Slot (immer da)  │
└─────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

### Ansicht „Helden“ (Standard)

Alle **16 Heldenplätze** untereinander. Pro Zeile: Klassensymbol, Name, Klasse und Level, dahinter die **14 Ausrüstungsslots**
(Waffe, Sekundär, Helm, Brust, Handschuhe, Stiefel, Beutel, Halskette, Ring, Ring, Trank 1–3, Flügel).
Ein Slot nimmt nur Items an, die dort erlaubt sind (Helm nur in Helm-Slots, Waffe nur der passenden Klasse usw.).

* Klick auf das **Klassensymbol** öffnet die *Held-Daten* (Ansicht 3). Bei leeren Plätzen (Symbol „+“) legen Sie dort einen Helden an.

### Ansicht „Spieler“

Das **Spieler-Inventar mit 168 Slots** (14 Spalten). Jeder Slot nimmt jedes Item an. Oben das Symbol **Spieler-Daten**
(Truhe) öffnet Ansicht 4.

### Ansicht „Held-Daten“ (über das Klassensymbol)

Drei Spalten:

* **Allgemein:** Haken *Held aktiv* (Abwählen löscht den Helden samt Ausrüstung; Anwählen legt einen Ritter Level 1 an),
  *Klasse* (beim Wechsel werden die Skill-Slots neu belegt), *Name*, *Level* (1–100), *Erfahrung (EP)* (daneben „Level-Up bei …“),
  *Besiegte Gegner*, *Karte* (−1 = Lager, sonst Nummer der Karte; daneben der Kartenname), *Partner* (−1 = keiner), Schalter
  *Autopilot*, *Auto-Weiter*, *Nur Hauptweg*. Rote Warnung, wenn Waffe oder Nebenhand nicht zur Klasse passen.
  Nicht editierbar (beim Laden neu berechnet): Position, Leben/Mana, Abklingzeiten, Buffs.
* **Kisten:** welche Stufen der Held einsammelt (sechs Schalter in Stufenfarben), die Anzahl **gesammelter Kisten** je Stufe und das
  **Karten-Level** der Kisten je Stufe (bestimmt den Inhalt beim Öffnen).
* **Skills:** die vier belegten Skill-Plätze (Taste Q/W/E/R; Zahl 1–6 = Skill der Klasse, 0 = leer; daneben der Name) und die Liste
  der sechs Skills der Klasse mit Freischalt-Level.

### Reiter „Zeit“

Oben stehen die Reiter *Helden*, *Spieler* und *Zeit*. Der Reiter *Zeit* zeigt fünf schmale Spalten nebeneinander: die Zeit des
Spielstands (bestimmt die Offline-Zeit beim nächsten Start) und die Endzeiten der vier Schriftrollen (aktiv, solange sie in der
Zukunft liegen). Jede Spalte zeigt die Zeit dreifach: als **Rohwert** (Unix-Sekunden, direkt editierbar), als **Datum** und als
**Abstand zur echten Zeit**. Knöpfe: *Jetzt*, ±1 h, ±8 h, ±24 h, *Letzter Monatstag (Vormonat)* und *Letzter Wochentag (Vorwoche)*
(Tageszeit bleibt, Wochenanfang = Montag; zum Testen der Shop-Limits) sowie *Löschen (0)*.

### Ansicht „Spieler-Daten“ (über das Truhen-Symbol)

* **Allgemein / Shop:** *Gold*, *Diamanten*, *Offline-Punkte*, *Spieler-Level* (daneben Anzahl freigeschalteter Heldenplätze), *Erfahrung*, *Besiegte Gegner*,
  *Aktive Anordnung* (0–3).
  Der Knopf *Shop-Zähler zurücksetzen* löscht alle Kauf-Zähler (Limits).
* **Anordnungen und Karten:** die vier Raster-Anordnungen mit je vier Feldern (Heldenplatz-Nummer wie in der Helden-Ansicht,
  0 = erste Zeile, −1 = leer). Darunter **Karten geschafft**: ein Knopf je Karte (grün = geschafft, rot = nicht; Klick schaltet um;
  Mauszeiger über dem Knopf zeigt den Kartennamen) sowie *Alle freischalten* und *Alle zurücksetzen*.

## Der Editor-Slot (rechts)

Der Editor-Slot ist eine „Schablone“: Sie bauen dort ein Item zusammen und setzen es dann in Slots ein.

| Feld | Bedeutung |
|---|---|
| *Leeren* | Editor-Slot leeren |
| *Kategorie* | Waffe, Sekundärwaffe, Helm, Brust, Handschuhe, Stiefel, Beutel, Halskette, Ring, Trank, Flügel, Material, Verstärkungsstein, Schriftrolle |
| *Stufe* | Normal … Legendär |
| *Klasse* / *Art* | bei Waffe/Sekundärwaffe die Klasse; bei Ring/Halskette der Schmucktyp; bei Trank die Sorte; bei Material die Art (Eisen, Stahl, Platin, Mithril; ohne Stufe); bei Verstärkungsstein Waffe/Rüstung/Schmuck; bei Schriftrolle die Sorte (Schriftrollen haben keine Stufe) |
| *Nummer* | „n von m“: welche Waffe bzw. Rüstung der Stufe |
| *Item-Level* | 0–21 (nur Waffe, Sekundärwaffe, Rüstung, Schmuck) |
| *Ladung (65535 = 100 %)* | nur bei Tränken (0–65535) |
| *Anzahl* | bei Material, Verstärkungsstein, Schriftrolle (1–9999) |

Darunter steht das **benötigte Helden-Level** des Items. Ungültige Kombinationen werden automatisch korrigiert (`EdNormalize`).

## Bedienung

**Maus (Standard):**
* Linke Maustaste **gedrückt halten und über Slots fahren**: der Inhalt des Editor-Slots wird in jeden Slot übernommen, der ihn akzeptiert.
* **Rechtsklick** auf einen Slot kopiert dessen Inhalt 1:1 in den Editor-Slot.

**Touch (`--touch`):**
* Slot antippen **markiert** ihn nur (nochmal antippen hebt die Markierung auf).
* Unten im Editor-Slot-Panel: **Überschreiben (set)** – Editor-Slot → markierter Slot (wie Linksklick); **Übernehmen (get)** –
  markierter Slot → Editor-Slot (wie Rechtsklick). Passt das Item nicht in den Ausrüstungsplatz, erscheint ein roter Hinweis.
* Zwei-Finger-Zoom und Bildschirmtastatur für Zahlen-/Textfelder funktionieren auch im Editor.

**Zahlen- und Textfelder:** anklicken, tippen, Enter. Die Knöpfe `-`/`+` ändern um 1. Auswahlfelder (Kategorie, Stufe …) haben
die Knöpfe `<` und `>` (auch Mausrad).

## Gut zu wissen

* Das Dateiformat ist binär und hängt an den C-Strukturen (`core.h`). Für ein lesbares Listing gibt es das Entwicklungswerkzeug
  `make savegame-parser` (siehe [COMPILE.md](COMPILE.md)).
* Zwischen verschiedenen Plattformen/ABIs (z. B. 32-Bit-Android) sind Spielstände nicht austauschbar.
* Auf UEFI gibt es den Editor nicht (kein `--editor`-Parameter dort).
