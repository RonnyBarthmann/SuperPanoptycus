# SuperPanoptycus – Handbuch für Spieler

## 1. Was ist SuperPanoptycus?

SuperPanoptycus ist ein **Idle-RPG**: Sie stellen Helden zusammen, rüsten sie aus – und sie kämpfen sich von selbst (per
**Autopilot**) durch Karten voller Monster. Sie greifen nur ein, wenn Sie wollen. Mit jedem Sieg gibt es Erfahrung, Gold und
**Kisten** mit Ausrüstung und Material. Daraus stellen Sie bessere Waffen und Rüstung her, verbessern sie und schicken die
Helden in schwerere Karten. Das Spiel läuft auch weiter, während Sie nicht hinsehen – und rechnet die Zeit, die Sie
**offline** waren, gibt es dafür **Offline-Punkte** (siehe Reiter *Offline*, Abschnitt 6).
Zeit, in der das Spiel aus war, geht also nicht verloren, wird aber nicht automatisch verrechnet: Sie bestimmen selbst, wofür
Sie die Punkte ausgeben.

**Ziel:** alle 10 Kapitel (Level 1 bis 100) schaffen, den letzten Boss im „Abgrund“ besiegen, alle Tempel und Ruinen
meistern und die seltenste Ausrüstung (Legendär) sammeln und auf Stufe 21 verbessern.

Alle Grafiken und Karten werden vom Spiel selbst erzeugt; es gibt keine Bilddateien.

## 2. Erste Schritte

Starten Sie `./superpanoptycus` (Windows: `superpanoptycus.exe`). Sie beginnen mit **einem Helden** und etwas Gold und Material
(`start_gold`, `start_material`). Der Held läuft schon im Autopilot. Mit **Tab** wechseln Sie die Ansichten.

* **Mausklick** auf die Karte = dorthin laufen (gedrückt halten = weiterlaufen); Klick auf ein Monster = angreifen. Der Autopilot pausiert dabei kurz.
* **Rechtsklick** = Grundangriff in Mausrichtung / Item anlegen oder ablegen (Helden-Reiter).
* Auf **Touchscreens** (Android, UEFI-Touch): 1 Finger = linke Maustaste, 2 Finger = zoomen/verschieben.

### Tasten

| Taste | Wirkung |
|---|---|
| `Tab` / `Shift+Tab` | durch die Ansichten blättern: Vollbild, Raster, Helden, Inventar, Herstellen, Shop, Karten, Offline, Einstellungen |
| `9` | 2×2-Raster |
| `g` | alle Kisten einsammeln |
| `Esc` | zurück / beenden |
| `F1` (gehalten) | Skill-Hilfe: alle Icons mit Level und Beschreibung |
| **Vollbild-Held:** `.` / `,` | nächster / vorheriger Held |
| `1`–`3` | Tränke (Slot 1–3) trinken |
| `q w e r` | Skills 1–4 |
| `a` | Autopilot an/aus |
| `n` | Auto-Weiter (nächste Karte automatisch starten) |
| `f` | Kisten dieses Helden einsammeln |
| **Reiter Helden:** `↑` `↓` | Held wählen |
| `x` (zweimal) | Held entlassen |
| **Reiter Inventar:** Pfeile | wählen |
| `Enter` / `e` | anlegen |
| `z` | Item zerlegen |
| `o` | sortieren |
| `v` | Verstärkungs-Fenster öffnen (Item muss einen Item-Level haben) |

## 3. Oberfläche

* **Vollbild-Ansicht:** ein Held, große Karte, unten Leben/Mana/Erfahrung, Skill-Leiste, Tränke, Autopilot-Symbol oben rechts.
* **Raster-Ansicht:** bis zu vier Helden gleichzeitig (2×2). Es gibt **4 speicherbare Anordnungen**.
* **Reiter Helden:** alle Heldenplätze mit Ausrüstung, Klasse, Level, Name (editierbar), Schalter „Autopilot“, „Auto-Weiter“,
  „Nur Hauptweg / Alle Abzweige“, „Karte wählen“. Rechtsklick/Button „Ablegen“ nimmt Ausrüstung ab; „Alles ablegen“ entlässt den Helden.
* **Reiter Inventar:** 168 Plätze. Anlegen, zerlegen, sortieren, verstärken; markierte Schriftrollen mit „Benutzen“ einlösen. Unten steht, welche Schriftrollen noch wie lange wirken.
* **Reiter Herstellen:** Unterreiter Hauptwaffen, Nebenwaffen, Rüstung, Schmuck/Tränke (kommt später) und Verbrauchsmaterial; links Heldenklasse bzw. Rüstungsteil, in der Mitte die scrollbare Rezeptliste, rechts Details und „Herstellen“. Siehe Abschnitt 6.
* **Reiter Shop:** Angebote in verschachtelten Reiterzeilen (Kostenlos, Premium, Zufallsbox, Allgemeine Waren und deren Unterreiter), bezahlt mit **Diamanten**; ein Klick auf „Kaufen“ öffnet zuerst eine Zusammenfassung (großes Symbol, Preis-Knopf), erst dieser Knopf kauft; Gold gibt es nur durch Kämpfe und Zerlegen. Siehe Abschnitt 6.
* **Reiter Karten:** Kapitel, Karten, Tempel und Ruinen auswählen; zeigt, welcher Held wohin geht.
* **Reiter Einstellungen:** Vollbild, Auflösung, Sichtweite, VSync, Bildrate, Schadenszahlen, Spielgeschwindigkeit, Autospeichern
  (siehe [CONFIG.md](CONFIG.md)). Änderung von `render_height` wirkt nach Neustart.
* Zahlenfelder: anklicken und tippen; `+`/`-` und Mausrad ändern den Wert sofort. Lange Listen haben Scrollbalken und lassen sich auch mit gedrückter Maustaste ziehen (wichtig für Touch/Android).
* **„+ Neuen Helden rekrutieren“** (Reiter Helden) öffnet ein Vollbild-Overlay: links die Heldenklassen, in der Mitte ein (generiertes) Artwork, rechts alle Besonderheiten der Klasse (Waffen, Tempo, Multiplikatoren, Fertigkeiten). Erst „Rekrutieren“ erstellt den Helden; Esc/„Abbrechen“ schließt.
* **Schriftrollen-Anzeige:** In der Vollbild-Ansicht stehen die aktiven Schriftrollen als Icons rechts neben dem HP/Mana-Kasten, in der Rasteransicht unten rechts alle vier (inaktive ausgegraut, Tooltip mit Wirkung und Restzeit).

## 4. Helden

### Klassen

| Klasse | Typ | Charakter |
|---|---|---|
| **Ritter** | Nahkampf | Schwer gepanzert, viel Leben (×1,5), Schild (Schadensreduktion). |
| **Magier** | Fernkampf | Viel Mana (×2,0), wenig Leben (×0,7), mächtige Arkanzauber, Reichweite 520. |
| **Bogenschütze** | Fernkampf | Schnell, viele Pfeile, hoher Angriffstempo, Reichweite 560. |
| **Krieger** | Nahkampf | Wuchtige Flächenschläge, langsam aber verheerend, Wurfbeil als Zweitwaffe. |
| **Assassine** | Nahkampf | Blitzschnell, sehr hohe Krit-Wirkung (×2,5), Gift, Dolche. |
| **Schamane** | Fernkampf | Blitze und Gift, heilt über Zeit, Traumfänger. |
| **Priester** | Fernkampf | Heiler und Lichtmagier, schützt mit Segen, Gebetbuch. |

### Level und Heldenplätze

* Helden und Spieler haben je Level 0–100 (`HERO_MAX_LEVEL`, `PLAYER_MAX_LEVEL`). Kills geben **Held-EP** und zusätzlich **Spieler-EP**.
* Der erste Held ist von Anfang an da; die **Heldenplätze 2 bis 16** werden mit dem **Spielerlevel** freigeschaltet
  (`hero_unlock_levels`, Standard 2, 3, 5, 10, 13, 16, 20, 25, 30, 35, 40, 50, 60, 70, 80).
* Ein Held kann Ausrüstung erst ab einem Mindest-Helden-Level tragen (je Waffe/Rüstung unterschiedlich, `slot_levels`).
* Stirbt die Gruppe, wartet die Karte `death_cooldown_seconds` (300 s), bevor sie neu startet (Button zum Überspringen).

### Skills

Jede Klasse hat **6 Skills**, freigeschaltet bei Held-Level **1, 5, 12, 20, 35, 55**. **4 davon** sind gleichzeitig belegt
(Tasten `q w e r`); der Autopilot setzt sie selbstständig ein ([AUTOPILOT.md](AUTOPILOT.md)). `F1` zeigt alle Skills im Spiel.

| Klasse | 1 | 5 | 12 | 20 | 35 | 55 |
|---|---|---|---|---|---|---|
| Ritter | Schildhieb | Wirbelwind | Sturmangriff | Eiserne Haut (+100 % Rüstung) | Kriegsruf (+50 % Angriff) | Erdbeben |
| Magier | Arkansalve | Arkanring | Arkanstrom | Schrotflinte | Blitzkette | Meteorregen |
| Bogenschütze | Pfeilfächer | Pfeilkreis | Pfeilhagel | Schrotpfeil | Giftpfeile | Pfeilregen |
| Krieger | Wuchtschlag | Kreissäge | Axtwurf | Berserker (+80 % Angriff) | Bodenstampfer | Blutrausch (+100 % Angriffstempo) |
| Assassine | Dolchfächer | Schattenschritt | Giftnebel | Klingentanz | Rauchbombe (+60 % Lauftempo) | Todesstoß |
| Schamane | Blitzschlag | Giftwolke | Donnerruf | Geisterheilung (25 %) | Sturmgeist (+50 % Angriffstempo) | Gewitter |
| Priester | Heiliger Strahl | Heilung (35 %) | Läuterung | Segen (+80 % Rüstung) | Himmelslicht | Göttlicher Zorn |

Skills kosten Mana und haben eine Abklingzeit. Arten: Fächer (mehrere Geschosse), Kreis/Nova (in alle Richtungen),
Kegel, Dash, Kette (springt zwischen Gegnern), Regen (Einschläge im Umkreis), Kanal (Dauerfeuer), Gift, Heilung, Buff.

### Kampf

* Schaden gegen Helden: `Rohschaden × k/(k + Rüstung) × (1 − Block/100)`, mindestens 1 (`k` wächst mit dem Level des Gegners).
* Heldenschaden schwankt ±10 %; **kritische Treffer**: Grundchance 5 % (höchstens 80 %), Schaden ×2,0 (Assassine ×2,5).
* Leben und Mana regenerieren langsam; Helme erhöhen Krit, Handschuhe das Angriffstempo, Stiefel das Lauftempo.

## 5. Items

### Stufen („Tier“)

Alles hat eine von **6 Seltenheitsstufen** mit durchgehender Farbe:

| Stufe | Farbe | Kistenchance pro Monster | Waffen/Rüstungen je Klasse | Shop ab Spielerlevel |
|---|---|---|---|---|
| Normal | grau | 1 : 10 | 7 (Held-Level 0–25) | 0 |
| Magisch | blau | 1 : 100 | 5 (20–50) | 8 |
| Selten | gelb | 1 : 1000 | 5 (40–80) | 20 |
| Einzigartig | orange | 1 : 10 000 | 5 (60–100) | 40 |
| Boss | rot | 1 : 100 000 | 1 (80) | 60 |
| Legendär | rosa | 1 : 1 000 000 | 1 (100) | 100 |

Das sind 24 Waffen je Klasse und 24 Rüstungssätze (Lumpen … Ewigkeits-Rüstung). Alle Werte stehen in `data/tiers.dat`; die
Stärke-Tabelle ist `data/strength.dat` (Vorlage: [Strength.ods](Strength.ods)).

### Ausrüstungsplätze (14)

Waffe, Zweitwaffe, Helm, Brust, Handschuhe, Stiefel, Beutel, 2 Ringe, Halskette, 3 Tränke, Flügel.

* **Waffen** (24 je Klasse, Stärke nach Tabelle × Klassenfaktor). **Zweitwaffen** je Klasse: Schild (Block), Kristallkugel (Mana),
  Köcher (Angriffstempo), Wurfbeil (Angriff), Wurfdolch (Krit), Traumfänger (Mana-Regeneration), Gebetbuch (Heilung).
* **Rüstung:** Helm (+Krit), Brust (+Kistenkapazität), Handschuhe (+Angriffstempo), Stiefel (+Lauftempo).
* **Beutel:** erhöht die Kistenkapazität.
* **Ringe und Halsketten** (nur in Kisten; Halskette = 2 Ringe): Krieger (Angriff + Krit), Assassine (Krit + Angriffstempo),
  Elementar (Mana + Regeneration), Leben (Leben + Regeneration).
* **Tränke** (Heil, Mana, Laufgeschwindigkeit, Rüstung, Angriffstempo): dauerhaft, haben **Ladung 0–100**; jeder Schluck
  kostet Ladung, jeder Kill lädt etwas nach. Nie verbraucht – nur leer.
* **Flügel:** großer Lauftempo-Bonus, **nur aus Kisten** (1 von `chest_wings_den` Kisten, sehr selten).
* **Material:** Eisen (Normal), Stahl (Magisch), Platin (Selten), Mithril (Einzigartig). Baumaterial zum Herstellen; man findet es in Kisten und gewinnt es beim Zerlegen. Stapelbar bis 9999.
* **Beutel:** erhöht die Kistenkapazität des Helden (Stufe Normal … Legendär); kein Item-Level.
* **Verstärkungssteine:** 18 Sorten = Waffe (inkl. Sekundärwaffe), Rüstung (Helm, Brust, Handschuhe, Stiefel) oder Schmuck (Ring, Halskette) mal 6 Stufen. Ein Stein wirkt nur bei Items derselben Art **und** Stufe. Stapelbar bis 9999.
* **Offline-Punkte (Reiter „Offline“):** Beim Start schreibt das Spiel für die Zeit seit dem letzten Speichern Punkte gut:
  `offline_points_per_hour` (60) je Stunde, für höchstens `offline_max_hours` (36) Stunden je Abwesenheit, insgesamt aber nie mehr als
  `offline_points_max` (3000). Ausgegeben werden sie mit fünf großen Knöpfen: **eine Stunde Schriftrollen-Wirkung** (je Rolle
  `offline_scroll_cost` = 30 Punkte; addiert sich wie das Benutzen einer Rolle, nur um 1 statt 3 Stunden) oder **Offline-Zeit nachholen** (60 Punkte je Stunde; drei Auswahlknöpfe über dem Preis: 1, 4 oder 16 Stunden). Beim Nachholen wird eine Stunde Fortschritt auf einmal gutgeschrieben (Kills, Gold, EXP, Kisten), als schnelle
  Näherung aus Heldenstärke und Karte (zu schwache Helden bringen wenig oder nichts; mit etwas Zufall; ohne Level-Aufstieg währenddessen
  und bewusst etwas unter dem Online-Ertrag), mit `offline_mode = 0` genau Schritt für Schritt. Dabei wirken keine Schriftrollen, und
  Kisten gibt es **ohne Rucksack-Limit** (auch wenn der Held danach online keine Kisten mehr aufnehmen kann). Eine Zusammenfassung bleibt
  offen, bis Sie sie mit „Bestätigen“ schließen. Alte Spielstände starten mit dem Maximum an Punkten.
* **Schriftrollen:** Erkundung, Erfahrung, Glück, Überfluss – stapelbar, siehe Abschnitt 6.

### Item-Level

Waffen, Sekundärwaffen, Rüstung und Schmuck lassen sich von Stufe 0 auf **20** verstärken (jede Stufe erhöht
Schmuck-/Zweitwaffeneffekte und die Stärke). Von 19 gibt es mit `level_skip_chance` (20 %) einen **Sprung auf 21**.
Beutel, Flügel und Tränke haben keinen Item-Level.

**Verstärken:** Item im Helden- oder Inventar-Reiter wählen und auf „Verstärken“ klicken (oder Taste `v`). Das Fenster zeigt
Item-Level, passenden Stein samt Bestand und die Erfolgschance. Jeder Versuch verbraucht **einen** Stein – ein Fehlschlag senkt
das Level **nicht**. Die Chance hängt vom aktuellen Level ab (`upgrade_chances`):

| Level | 0–3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Chance | 100 % | 80 | 75 | 70 | 65 | 60 | 50 | 40 | 30 | 25 | 20 | 10 | 9 | 8 | 7 | 5 | 3 |

Gold und Material werden zum Verstärken **nicht** mehr gebraucht. Steine bekommt man im Shop, durch Herstellen und Zerlegen.

## 6. Kisten, Herstellen, Zerlegen, Shop

* **Kisten:** Kisten **liegen in der Karte** verteilt (auch in Abzweigen und Geheimräumen). Ihre Zahl entspricht der alten
  Beute-Wahrscheinlichkeit: je Monster `monster_chest_rolls` Würfe auf die Kistenchance der Stufe (1 : 10 normal, 1 : 100
  magisch …). Man sammelt sie durch Berühren ein. Bei jedem neuen Durchlauf werden sie neu verteilt. Die Kistenkapazität ist
  `chest_base_capacity` (10) **plus** Beutel und Brustrüstung; ist der Rucksack voll, **bleibt die Kiste liegen**. In der Kiste ist mit
  `chest_item_percent` (10 %) ein Item, sonst Material: Normal 1× Eisen, Magisch 1× Stahl, Selten 1× Platin, Einzigartig 1× Mithril, Boss 10× Mithril, Legendär 100× Mithril.
  **Auto-Zerlegen:** Der Knopf *Auto-Zerlegen* (Inventar, neben „Alle Kisten einsammeln“) öffnet eine Auswahl der Stufen, deren Ausrüstung beim Öffnen von Kisten (Taste `g` / `f`, Knopf *Einsammeln*) sofort zerlegt wird; Material, Steine und Gold landen direkt im Inventar. Die Auswahl steht im Spielstand.
* **Herstellen:** Ein Rezept wird durch Klick auf die ganze Zeile gewählt. Über „Herstellen“ steht eine Mengenzeile `max | +10 | − Zahl + | −10 | 0`; „max“ = so viele, wie Material, Gold und freie Inventarplätze erlauben. Die Rezepte stehen in `data/craft.dat`; je Rezept ein Stapel Material (oder Verstärkungssteine) plus Gold. Die Rezepte gelten für alle Heldenklassen bzw. alle Rüstungsteile gleich.
  * *Hauptwaffen* und *Rüstung* nach Stufe und Mindest-Level, z. B. Normal Level 1: 2× Eisen / 100 Gold … Level 25: 80× Eisen / 8000 Gold; Magisch 10–50× Stahl (30.000–150.000 Gold); Selten 10–50× Platin (250.000–1.500.000 Gold); Einzigartig 10–50× Mithril (2–10 Mio. Gold); Boss-Level-80: 500× Mithril / 50 Mio. Gold. Das Level-0-Item der Stufe Normal gibt es nicht als Rezept – Helden bekommen es beim Anwerben.
  * *Nebenwaffen:* je 25× Eisen / Stahl / Platin / Mithril (10.000 / 100.000 / 1 Mio. / 15 Mio. Gold), Boss 1500× Mithril / 90 Mio. Gold.
  * *Verbrauchsmaterial:* Stahl = 10× Eisen (5000 Gold), Platin = 10× Stahl (10.000), Mithril = 10× Platin (50.000); Verstärkungssteine der nächsten Stufe aus 10 Steinen der Vorstufe; Schmuck-Steine zusätzlich aus 10 Waffen- oder 20 Rüstungssteinen derselben Stufe.
  * Schmuck, Tränke, Flügel und legendäre Ausrüstung sind nicht herstellbar.
* **Zerlegen:** Im Inventar „Zerlegen“ (Tasten `z` oder `s`; die Markierung bleibt danach auf dem Slot, sodass man mit den Pfeiltasten direkt weitermachen kann; daneben „Gleiches zerlegen“: zerlegt alle Gegenstände mit demselben Item-String, bei Ausrüstung mit gleichem Item-Level; `Shift+S` wirkt wie `s`, da zerlegbare Items nie stapelbar sind) für Waffen, Nebenwaffen, Rüstung, Beutel, Schmuck, Tränke und Flügel. Es gibt immer Material und Gold: Normal 1× Eisen / 1000, Magisch 1× Stahl / 10.000, Selten 1× Platin / 100.000, Einzigartig 1× Mithril / 1 Mio., Boss 50× Mithril / 10 Mio., Legendär 250× Mithril / 100 Mio. Dazu Verstärkungssteine des passenden Typs und der Stufe des Items: so viele, wie man im Durchschnitt zum Erreichen des Item-Levels brauchte (Summe 1/Erfolgschance), plus 1; ein ungelevelt aufwertbares Item gibt 1 Stein. Beutel, Flügel, Tränke und Schmuck ohne Aufwertung geben keine Steine. Ein Verkaufen gibt es nicht mehr. **Massen-Zerlegen:** Der Button im Inventar-Kopf öffnet ein Fenster mit Filtern nach Stufe (Normal, Magisch voreingestellt) und Art (Waffen/Nebenwaffen, Rüstung, Beutel, Tränke voreingestellt; Ringe/Halsketten und Flügel abwählbar); der Haken „Nur Gegenstände bis Helden-Mindestlevel“ mit Zahlenfeld begrenzt auf das benötigte Helden-Level (z. B. 1 = nur „Low-Level-Müll“); aufgewertete Items werden nur mit dem Haken „Auch aufgewertete“ mitzerlegt. Das Fenster zeigt vorab Anzahl, Material, Gold und Steine. Ist kein Platz frei, passiert nichts.
* **Verstärken:** nur mit Verstärkungssteinen (siehe oben).
* **Shop:** Die Angebote stehen in `data/shop.dat` (siehe [CONFIG.md](CONFIG.md)). Bezahlt wird mit **Diamanten** (Kostenloses kostet 0).
  * *Kostenlos* → *Täglich*: 30 zufällige Verstärkungssteine, je 1 Schriftrolle (Erkundung, Erfahrung, Glück, Überfluss), 1000 Diamanten; *Wöchentlich*: 2000 Diamanten; *Monatlich*: 5000 Diamanten.
  * *Premium* → *Flügel*: Normal bis Legendär (Magisch 4×, Selten 2×, Einzigartig/Boss/Legendär je 1× pro Savegame).
  * *Zufallsbox* → *Schmuck*: zufällige Ringe und Halsketten (teils kostenlos täglich, teils gegen Diamanten; Stufe wie bei Kisten-Drops, Level 0).
  * *Allgemeine Waren* → *Aufwertung*: 30 zufällige Waffen-/Rüstungs-/Schmuck-Steine (täglich begrenzt); → *Beutel*: Normal bis Legendär; (Material gibt es nicht im Shop).
  * **Limits:** *Täglich* setzt sich beim Wechsel des Kalendertags zurück, *Wöchentlich* beim Wechsel von Sonntag auf Montag, *Monatlich* beim Monatswechsel (lokale Gerätezeit), *Savegame* nie. Eine Uhr-Umstellung wird nicht verhindert.
  * Ein Kauf wird **abgelehnt**, wenn das Inventar nicht genug freie Plätze hat; dann wird weder bezahlt noch das Limit verbraucht.
* **Schriftrollen:** Im Inventar wählen und „Benutzen“. Jede wirkt **3 Stunden** Echtzeit (`scroll_hours`); weiteres Benutzen verlängert um 3 Stunden. Im Savegame steht nur die Endzeit; **im Offline-Fortschritt wirken sie bis zu ihrer Endzeit mit**: eine Rolle, die beim Beenden lief, galt für die ganze nachgespielte Zeit bis zum Ablauf (die Simulation rechnet ab dem Speicherzeitpunkt).
  * *Erkundung:* Kistenchance jeder Stufe ×2.
  * *Erfahrung:* jedes Monster gibt doppelte EP (Held und Spieler).
  * *Glück:* Kistenchance ×2 / ×4 / ×8 / ×16 / ×32 / ×64 für Normal … Legendär. Mit Erkundung multipliziert; höchstens 100 %.
  * *Überfluss:* doppeltes Gold je Monster **und** doppelter Gold-Bonus am Kartenende.

## 7. Kapitel und Karten

Es gibt **10 Kapitel**; jedes besteht aus 10 Karten, deren Monster-Level von Karte zu Karte wächst. Das **Ende einer Karte**
kommt mit dem Tod des **Bosses** am Ende des Hauptwegs. Danach (Auto-Weiter) startet die nächste.

| Kapitel | Name | Level | Helden auf der Karte |
|---|---|---|---|
| 1 | Grenzland | 1–10 | 1 |
| 2 | Dunkelwald | 11–20 | 1 |
| 3 | Sumpf der Vergessenen | 21–30 | 1 |
| 4 | Aschewüste | 31–40 | 1 |
| 5 | Frostgipfel | 41–50 | 1 |
| 6 | Kristallhöhlen | 51–60 | 2 |
| 7 | Verlorene Stadt | 61–70 | 2 |
| 8 | Vulkanschmiede | 71–80 | 2 |
| 9 | Schattenreich | 81–90 | 2 |
| 10 | Der Abgrund | 91–100 | 2 |

Die Welt wird von Kapitel zu Kapitel zerstörter (Gestaltung 1–10). **Zwei Helden** auf einer Karte: Monster haben dann
`party_hp_mul` (1,6×) mehr Leben.

**Tempel** (zähe Gegner, ×6 Leben) und **Ruinen** (harte Gegner, ×5 Angriff) werden nach einem Kapitel freigeschaltet
(`after_chapter`). Es gibt je 10: Tempel mit Level 5, 15, … 95 (Eisen, Feuer, Wasser, Sturm, Erde, Schatten, Licht, Zeit,
Himmel, Ewigkeit), Ruinen mit Level 10, 20, … 100. Beide geben mehr Erfahrung (×1,6) und werden mit der Nummer dunkler.

**Wegeaufbau:** Jede Karte hat einen Hauptweg (Start → Boss), Seitengassen (manche enden in einem Zwischenboss) und Plätze.
Wege sind 5 m breit. Mit dem Schalter „Nur Hauptweg“ ignoriert der Held die Seitengassen.

## 8. Monster

| Typ | Verhalten |
|---|---|
| Dämon | Standard-Nahkämpfer |
| Schleim | langsam, viel Leben |
| Fledermaus | schnell, flatterhaft, wenig Leben |
| Unhold | groß, langsam, schlägt hart |
| Spucker | Fernkämpfer, hält Abstand und schießt |

* Stufe der Monster: meist Normal; je nach Karte erscheinen auch Magische, Seltene, Einzigartige, Legendäre (`monster_spawn_percent`).
  Höhere Stufen haben mehr Leben, Angriff, Erfahrung, Gold und **mehr Kisten-Würfe**.
* **Zwischenboss** (Stufe Selten, ×1,3 groß) am Ende mancher Seitengassen, **Boss** (Stufe Boss, ×1,7 groß) am Ende des Hauptwegs:
  schießen Projektilringe. Siehe [AUTOPILOT.md](AUTOPILOT.md), Teil B.
* Monster-Leben, -Angriff und -Rüstung wachsen mit dem Karten-Level exponentiell (`power_*`, `monster_*_factor`).

## 9. Speichern, Dateien

Das Spiel speichert automatisch (`autosave_seconds`, 30 s), beim Beenden und (Android) beim Wechsel in den Hintergrund.
Pfade für Spielstand und Einstellungen: [CONFIG.md](CONFIG.md). Mit `--local` (oder `superpanoptycus-portable.sh`/`.bat`) liegt alles
neben dem Programm im Ordner `data/`.

### Savegame-Editor

`./superpanoptycus --editor` (Spiel dabei **nicht** laufen lassen; vorher entsteht `superpanoptycus.dat.bak`):

* **Helden:** alle 16 Plätze mit Ausrüstung; Klick auf das Klassensymbol öffnet Level, EP, Name, Karte, Kisten, Skills.
* **Spieler:** Inventar (168 Slots), „Spieler-Daten“ (Gold, Diamanten, Level, EP, Schriftrollen-Endzeiten, Anordnungen, geschaffte Karten, Shop-Limits).
* **Editor-Slot** (rechts): Kategorie, Stufe, Art, Nummer, Item-Level bzw. Anzahl einstellen; linke Maustaste halten und über Slots
  fahren setzt das Item in jeden passenden Slot; Rechtsklick auf einen Slot kopiert ihn in den Editor-Slot.
* Mit `--touch`: Slots werden nur markiert; Buttons „Überschreiben (set)“ und „Übernehmen (get)“ übertragen.

## 10. Entwicklermodus (`--debug`)

Mit `--debug` (oder `debug = 1` in `superpanoptycus.conf`) kommen hinzu:

* **Einstellungen:** Sichtweite, Spielgeschwindigkeit, Autospeichern und die Wandkollision (`collision`, 0 = Helden laufen durch Wände).
* **4×4-Raster:** eine fünfte Anordnung unter dem Raster mit allen 16 Heldenplätzen (Platz n = Held n).
* **God-View** (eigener Reiter): freie Kamera über den gesamten Adressraum aller Karten. Mausrad = Zoom um den Mauszeiger (unbegrenzt),
  Ziehen = Verschieben, Klick auf einen Helden = dessen Vollbild. Tasten `+` / `-` zoomen, `0` zeigt alles, `h` springt zum nächsten Helden;
  die Knöpfe „Alles zeigen“, „Zoom 1x“ und „Nächster Held“ tun dasselbe. Weit herausgezoomt gibt es eine Übersicht (Kartenrahmen, Wegenetz,
  Helden und Bosse als Markierungen), weiter innen kommen Kartenstücke und schließlich die echten Figuren dazu. Je Bild werden höchstens
  1500 Kartenstücke angefordert (die der Bildmitte nächsten); schon erzeugte werden bis zu 40 000 sichtbaren gezeichnet. Ein Infofeld unten links zeigt
  Weltposition, Layout und Variante unter dem Mauszeiger.

