# Konfiguration

Alle Einstellungen und das Balancing liegen in lesbaren Textdateien (`#` = Kommentar, `schlüssel = wert`). Fehlerhafte
Pflichtdateien werden beim Start als Liste gemeldet (das Spiel startet dann nicht).

## 1. Wo liegen die Dateien?

| Datei | normal (Linux) | normal (Windows) | mit `--local` / `--portable` |
|---|---|---|---|
| Einstellungen `superpanoptycus.conf` | `~/.config/superpanoptycus/` (bzw. `$XDG_CONFIG_HOME/superpanoptycus/`) | `%APPDATA%\superpanoptycus\` | `data/superpanoptycus.conf` |
| Spielstand `superpanoptycus.dat` | `~/.local/share/superpanoptycus/` (bzw. `$XDG_DATA_HOME/superpanoptycus/`) | `%APPDATA%\superpanoptycus\` | `data/superpanoptycus.dat` |
| Vorlage | `data/superpanoptycus.default.conf` | | |

* Die jeweils andere Variante wird ignoriert.
* Fehlt `superpanoptycus.conf`, wird sie aus `data/superpanoptycus.default.conf` angelegt. Das Spiel schreibt sie neu, wenn Sie
  in der Ansicht „Einstellungen“ etwas ändern.
* `superpanoptycus-portable.sh` / `.bat` starten das Spiel mit `--local`.
* Android: App-Speicher; UEFI: eingebettete Konfiguration, siehe [ANDROID.md](ANDROID.md), [UEFI.md](UEFI.md).

## 2. Format der `superpanoptycus.conf`

* Eine Zeile je Einstellung: `name = wert`. Zahlen mit Punkt als Dezimaltrenner. Unbekannte Namen werden mit einer Warnung auf
  stderr ignoriert; ein Wert, der keine Zahl ist, ebenfalls.
* Einstellungen, die im Spiel unter **Einstellungen** änderbar sind (`fullscreen`, `render_height`, `render_distance`, `vsync`, `max_fps`,
  `floating_text`, `collision`, `gamespeed`, `autosave_seconds`), haben zusätzlich `name_min`, `name_max` und `name_step` (Schrittweite). Werte
  **außerhalb** des Bereichs bleiben aus der Datei erhalten, bis sie in der Ansicht geändert werden. Mit `debug = 1` zeigt die Ansicht
  zusätzlich Sichtweite, Spielgeschwindigkeit und Autospeichern.
* `hero_unlock_levels` ist eine Liste (Komma getrennt, höchstens 15 Werte).
* Alte Schlüssel (`renderHeight`, `renderDistance`) werden übernommen; `hero_slots_start/max` werden ignoriert.
* Die Kurzschreibweise der Wachstumsformeln: `PowerCurve(Level) = power_base · 10^(power_exp · Level / 100)`.

## 3. Alle Schlüssel der `superpanoptycus.conf`

Die Abschnitte entsprechen der Datei. Die Standardwerte stammen aus `data/superpanoptycus.default.conf` bzw. `config.h`
(X-Makro `CFG_LIST`; dort neue Schlüssel eintragen).

### Helden

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `hero_unlock_levels` | `2,3,5,10,13,16,20,25,30,35,40,50,60,70,80` | – | Mindest-Spielerlevel für den zweiten, dritten, ... Helden (höchstens 15 Werte; der erste Held ist von Anfang an da) |

### Fenster und Anzeige

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `window_width` | `1280` | – | Startbreite des Fensters in Pixeln |
| `window_height` | `720` | – | Starthöhe des Fensters in Pixeln |
| `fullscreen` | `0` | 0 … 1 (Schritt 1) | Vollbild (0 = Fenster, 1 = Vollbild) |
| `render_height` | `1080` | 360 … 2160 (Schritt 120) | Interne Render-Auflösung (Höhe in Pixeln, Breite = 16:9) |
| `render_distance` | `1024` | 256 … 4096 (Schritt 128) | Sichtweite der Kartenkacheln |
| `vsync` | `1` | 0 … 1 (Schritt 1) | Vertikale Synchronisation (0 = aus, 1 = an) |
| `force_software` | `0` | – | Software-Renderer erzwingen (0 = nur wenn die Grafikkarte nicht nutzbar ist, 1 = immer; auch: --software oder SUPERPANOPTYCUS_SOFTWARE_RENDERING=1) |
| `sw_threads` | `-1` | – | Render-Threads des Software-Renderers (0 = aus, -1 = halbe Anzahl der System-Threads, ab 2; n = feste Anzahl) |
| `max_fps` | `60` | 0 … 360 (Schritt 10) | Maximale Bildrate (0 = unbegrenzt) |
| `floating_text` | `1` | 0 … 1 (Schritt 1) | Schadenszahlen anzeigen (0 = aus, 1 = an) |

### Kartenerzeugung

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `map_chunk_size` | `512` | – | Kantenlänge der erzeugten Kartenstücke (Zweierpotenz: 128 bis 4096) |
| `map_workers` | `0` | – | Threads für die Kartenerzeugung (0 = automatisch: Kerne - 1, -1 = keine Threads) |
| `map_memory_mb` | `0` | – | Speichergrenze für Kartenstücke in MB (0 = automatisch: ein Viertel des freien Arbeitsspeichers, 128 bis 2048) |
| `map_timeout_seconds` | `120` | – | Ungenutzte Kartenstücke werden nach dieser Zeit verworfen (0 = nie) |

### Spielablauf

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `collision` | `1` | 0 … 1 (Schritt 1) | Kollision mit Wänden (0 = aus: Helden, Monster und Geschosse laufen durch alles, 1 = an) |
| `gamespeed` | `1` | 0.1 … 4 (Schritt 0.1) | Spielgeschwindigkeit (1 = normal, kleiner als 1 = Zeitlupe) |
| `autosave_seconds` | `30` | 5 … 600 (Schritt 5) | Automatisches Speichern alle x Sekunden |
| `start_gold` | `150` | – | Gold bei einem neuen Spiel |
| `start_material` | `20` | – | Eisen bei einem neuen Spiel |

### Entwickleroptionen

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `debug` | `0` | – | 1 = Entwicklermodus (auch per --debug): zeigt Sichtweite, Spielgeschwindigkeit, Autospeichern und Wandkollision in den Einstellungen, dazu 4×4-Raster und God-View |

### Progression

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `power_base` | `5` | – | Grundwert der Stärke-Kurve bei Level 0 (PowerCurve = base * 10^(exp * Level / 100)) |
| `power_exp` | `5.69897` | – | Steilheit der Stärke-Kurve (5.7 = 5 bei Level 0, 2.5 Mio bei Level 100) |
| `monster_hp_factor` | `6` | – | Monster-Leben = Faktor * Stärke-Kurve(Map-Level) |
| `monster_atk_factor` | `0.5` | – | Monster-Angriff = Faktor * Stärke-Kurve(Map-Level) |
| `monster_armor_factor` | `4` | – | Monster-Rüstung = Faktor * Stärke-Kurve(Map-Level) |
| `monster_count_per_level` | `0.01` | – | Zusätzliche Monster je Spawnpunkt und Map-Level (0.01 = bei Level 100 doppelt so viele) |
| `gold_per_kill_factor` | `0.6` | – | Gold pro Kill = Faktor * Stärke-Kurve(Monster-Level) * Gold-Faktor der Monsterstufe |
| `stage_bonus_first` | `60` | – | Gold-Bonus beim ersten Abschluss einer Karte (Vielfaches des Kill-Golds) |
| `stage_bonus_repeat` | `15` | – | Gold-Bonus bei jedem weiteren Abschluss einer Karte |
| `hero_xp_base` | `100` | – | Erfahrung für Held-Level 1: base * 10^(growth * Level + curve * (Level/100)^2) |
| `hero_xp_growth` | `0.1` | – | Lineares Wachstum der Heldenerfahrung (Exponent je Level) |
| `hero_xp_curve` | `3.3` | – | Zusätzliche Verteuerung hoher Held-Level (quadratischer Exponent) |
| `kill_xp_base` | `4` | – | Erfahrung je Kill = base * 10^(growth * Monster-Level) |
| `kill_xp_growth` | `0.1` | – | Wachstum der Kill-Erfahrung je Monster-Level |
| `player_xp_base` | `300` | – | Erfahrung für Spieler-Level 1: base * 10^(growth * Level) |
| `player_xp_growth` | `0.15` | – | Wachstum der Spieler-Erfahrung je Level |
| `player_xp_share` | `1` | – | Anteil der Kill-Erfahrung, den der Spieler zusätzlich erhält (1 = gleich viel wie der Held) |

### Helden (Werte, Autopilot-Reichweiten)

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `hero_hp_base` | `150` | – | Leben eines Helden bei Level 0 (mal Klassenfaktor) |
| `hero_hp_growth` | `4.6` | – | Lebenswachstum: 10^(growth * Level / 100) |
| `hero_mana_base` | `100` | – | Mana bei Level 0 (mal Klassenfaktor) |
| `hero_mana_growth` | `1.2` | – | Manawachstum: 10^(growth * Level / 100) |
| `hero_atk_base` | `3` | – | Angriff bei Level 0 (mal Klassenfaktor) |
| `hero_atk_growth` | `3` | – | Angriffswachstum: 10^(growth * Level / 100) |
| `mapgen_lookahead` | `1` | – | Vorausschau in Sekunden: Karten werden dort zuerst erzeugt, wo der Held voraussichtlich sein wird (0 = aus) |
| `hero_aggro_range` | `720` | – | Entfernung, ab der der Autopilot Gegner angreift |
| `hero_retreat_hp` | `0.22` | – | Autopilot zieht sich zurück, wenn das Leben darunter fällt (Anteil) und kein Heiltrank da ist |
| `hero_retreat_resume_hp` | `0.6` | – | Autopilot kämpft wieder, wenn das Leben darüber liegt (Anteil) |
| `death_cooldown_seconds` | `300` | – | Sekunden Wartezeit nach dem Tod eines Helden (bzw. der Gruppe), bis die Karte neu startet |

### Karten

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `party_hp_mul` | `1.6` | – | Monster-Leben-Faktor auf Karten für zwei Helden |
| `temple_hp_mul` | `6` | – | Tempel: Monster-Leben-Faktor (zähe Gegner) |
| `temple_atk_mul` | `0.5` | – | Tempel: Monster-Angriff-Faktor |
| `temple_xp_mul` | `1.6` | – | Tempel: Erfahrungs-Faktor |
| `ruins_hp_mul` | `0.6` | – | Ruinen: Monster-Leben-Faktor |
| `ruins_atk_mul` | `5` | – | Ruinen: Monster-Angriff-Faktor (harte Gegner) |
| `ruins_xp_mul` | `1.6` | – | Ruinen: Erfahrungs-Faktor |

### Monster

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `miniboss_tier` | `2` | – | Stufe der Zwischenbosse (0 = Normal ... 5 = Legendär) |
| `boss_tier` | `4` | – | Stufe der Endbosse |
| `miniboss_size` | `1.3` | – | Größenfaktor Zwischenboss |
| `boss_size` | `1.7` | – | Größenfaktor Endboss |
| `boss_speed_mul` | `0.9` | – | Tempofaktor Endboss |
| `monster_aggro` | `900` | – | Aggro-Reichweite normaler Monster |
| `boss_aggro` | `1200` | – | Aggro-Reichweite von Bossen und Zwischenbossen |
| `monster_active_range` | `1400` | – | Nur Monster in dieser Entfernung zu einem Helden bewegen sich und kämpfen |
| `monster_density` | `1` | – | Faktor für die Anzahl der Monster auf den Karten (1 = Standard) |

### Kisten und Items

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `chest_base_capacity` | `10` | – | Kistenkapazität eines Helden ohne Ausrüstung |
| `chest_item_percent` | `10` | – | Wahrscheinlichkeit (%), dass eine Kiste ein Item statt Material enthält |
| `chest_wings_den` | `400` | – | Flügel: 1 von x Kisten (extrem selten) |
| `level_skip_chance` | `20` | – | Chance (%) beim erfolgreichen Verstärken von Level 19 direkt auf 21 zu springen |
| `upgrade_chances` | `100,100,100,100,80,75,70,65,60,50,40,30,25,20,10,9,8,7,5,3` | – | Erfolgschance (%) eines Verstärkungsversuchs, je aktuellem Item-Level 0–19 (20 Zahlen, Komma getrennt). Ein Fehlschlag verbraucht nur den Stein. |
| `scroll_hours` | `3` | – | Wirkdauer einer Schriftrolle in Stunden (Echtzeit); weitere Benutzung verlängert |
| `loot_w_weapon` | `8` | – | Gewicht Waffen bei Item-Drops |
| `loot_w_offhand` | `8` | – | Gewicht Sekundärwaffen |
| `loot_w_helm` | `8` | – | Gewicht Helme |
| `loot_w_chest` | `8` | – | Gewicht Brustpanzer |
| `loot_w_gloves` | `8` | – | Gewicht Handschuhe |
| `loot_w_boots` | `8` | – | Gewicht Stiefel |
| `loot_w_bag` | `4` | – | Gewicht Beutel |
| `loot_w_potion` | `8` | – | Gewicht Tränke |
| `loot_w_ring` | `2` | – | Gewicht Ringe |
| `loot_w_necklace` | `1` | – | Gewicht Halsketten (halb so oft wie Ringe) |

### Shop

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|

### Autopilot

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `autopilot_watchdog_minutes` | `10` | – | Hat ein Held so lange keinen neuen Wegpunkt erreicht (Spielminuten), wird er zum Start versetzt und alle Wegpunkte gelten wieder als unentdeckt (0 = aus) |
| `view_click_cooldown_ms` | `500` | – | Nach dem Öffnen einer Helden-Ansicht werden Klicks auf die Karte so lange ignoriert (Millisekunden), damit der Autopilot nicht unterbrochen wird |

### Spielstand

| Schlüssel | Standard | Bereich im Spiel | Bedeutung |
|---|---|---|---|
| `offline_max_hours` | `36` | – | Offline-Punkte: Abwesenheit, die höchstens in Punkte umgerechnet wird (Stunden; 0 = keine Punkte) |
| `offline_points_per_hour` | `60` | – | Offline-Punkte je Stunde Abwesenheit; zugleich der Preis für 1 Stunde Offline-Zeit nachholen |
| `offline_points_max` | `3000` | – | Absolutes Maximum an Offline-Punkten (ältere Spielstände starten damit) |
| `offline_scroll_cost` | `30` | – | Preis in Offline-Punkten für 1 Stunde Wirkung einer Schriftrolle |
| `offline_mode` | `1` | 0–1 | Nachholen von Offline-Zeit: 1 = Näherung (sofort berechnet, Ertrag etwas unter dem Online-Wert), 0 = Schritt für Schritt nachspielen (genau, aber langsam) |

## 4. Weitere Datendateien (`data/`)

Diese Dateien sind **Pflichtdateien** neben der Konfiguration (gleiches Format; `[abschnitt]`-Blöcke).

| Datei | Inhalt |
|---|---|
| `strength.dat` | `armor_weight` (Anteile Helm/Brust/Handschuhe/Stiefel), `offhand_strength`, `item_level_bonus`, Rüstungs-Maxima (`helm_crit_max`, `gloves_attack_speed_max`, `boots_move_speed_max`), Faktoren der Sekundärwaffen (`offhand_*`) und des Schmucks (`jewelry_*`, `necklace_factor`), je Klasse ein `[class]`-Block (`hp`, `mana`, `attack`, `move_speed`, `range`, `attack_interval`, `ranged`) und die `[table]` mit der Stärke je Waffen-/Rüstungsslot und Item-Level 0–21 (Vorlage: [Strength.ods](Strength.ods), Y3:AU27, Ritter-Referenz, logarithmisch). Die Zeilenzahl muss der Summe aller `slot_levels` in `tiers.dat` entsprechen. |
| `tiers.dat` | genau sechs `[tier]`-Blöcke (Normal … Legendär): Name, Farben, `chest_denominator`, `slot_levels`, `effect_pct`, `wings_speed_pct`, `bag_capacity`, `chest_armor_capacity`, `potion_*`, Monster-Faktoren (`monster_*`), `monster_spawn_percent`, `monster_chest_rolls`. Der Kopf der Datei erklärt jeden Schlüssel. |
| `shop.dat` | die Shop-Angebote, je ein `[offer]`-Block: `id` (eindeutig, max. 31 Zeichen; daran hängt der Kauf-Zähler im Spielstand), `path` (Reiterebenen mit `/`, z. B. `Kostenlos/Täglich`; die Reiter ergeben sich aus den Pfaden in Dateireihenfolge), `name`, `info`, `give` (Item-ID wie `wings_magic`, `bag_rare`, `scroll_luck` oder `diamonds`, `random_stone`, `random_stone_weapon`/`_armor`/`_jewelry`, `random_ring`, `random_necklace`, `material_shop`), `amount`, `limit` (`none`, `daily N`, `weekly N`, `monthly N`, `savegame N`), `cost` (Diamanten). |
| `craft.dat` | die Herstellungsrezepte, je ein `[recipe]`-Block: `group` (`weapon`, `offhand`, `armor`, `material`, `stone`, `jewelstone`), `tier` + `level` (Waffen/Rüstung: Stufe und Mindest-Level des Slots aus `slot_levels`; Nebenwaffen nur `tier`) oder `out` (Item-ID des Ergebnisses), `in` (Item-ID des Stapels, z. B. `iron`, `steel`, `platinum`, `mithril`, `stone_weapon_normal`), `amount`, `gold`. Die Rezepte gelten für alle Heldenklassen bzw. Rüstungsteile. |
| `monsters.dat` | die fünf Monstertypen (`[monster]`): `name`, `hp`, `attack`, `speed`, `radius`, `ranged`. |
| `maps.dat` | `[layout]`-Blöcke (Sidescroller-Karten, siehe [MAPGEN.md](MAPGEN.md)), `[chapter]`, `[temple]`, `[ruins]`. Anzahl der Karten, Kapitel, Tempel und Ruinen ist frei wählbar; alte Spielstände werden beim Laden auf den neuen Aufbau umgerechnet. Der Kopf der Datei erklärt alle Schlüssel. |

Fest im Quelltext (nicht konfigurierbar): Zahl der Stufen (6), Klassen (7), Ausrüstungsplätze (14), Heldenplätze (16), Inventar (168),
Skills ([SOURCECODE.md](SOURCECODE.md), `data.c`).

## 5. Kommandozeilenparameter

| Parameter | Wirkung |
|---|---|
| `--help`, `-h`, `/?` | Hilfe anzeigen und beenden (ein unbekannter Parameter zeigt „Unbekannter Parameter“ und die Hilfe) |
| `--local`, `--portable` | Einstellungen und Spielstand im Ordner `data/` statt im Benutzerverzeichnis |
| `--software` | Software-Renderer erzwingen ([RENDERING.md](RENDERING.md)) |
| `--debug` | Entwicklermodus: zusätzliche Einstellungen (Sichtweite, Spielgeschwindigkeit, Autospeichern, Wandkollision), das 4×4-Raster (alle 16 Plätze) und die **God-View** (freie Kamera, siehe [MANUAL.md](MANUAL.md#entwicklermodus---debug)) |
| `--editor` | Savegame-Editor starten ([EDITOR.md](EDITOR.md)) |
| `--touch` | Touch-Bedienung des Editors (Slots markieren + set/get) |
| `--livemap`, `--mapview` | Live-Vorschau für `[layout]`-Blöcke ([MAPGEN.md](MAPGEN.md)) |
| `--dumpmaps [Ordner]` | alle Karten in allen Variationen als PNG ausgeben (ohne Fenster) |

## 6. Umgebungsvariablen

### Für Anwender

| Variable | Wirkung |
|---|---|
| `SUPERPANOPTYCUS_SOFTWARE_RENDERING=1` | Software-Renderer benutzen (wie `--software` / `force_software = 1`) |
| `SUPERPANOPTYCUS_SW_THREADS=n` | überschreibt `sw_threads` (0 = aus, −1 = halbe Thread-Zahl, n = fest) |
| `SUPERPANOPTYCUS_NOSHM=1` | beim direkten X11-Fenster kein MIT-SHM benutzen (z. B. bei Remote-X11) |
| `SUPERPANOPTYCUS_FPS=1` | gibt alle 2 s Bildrate, Simulationsrückstand, offene Kartenaufträge und Kartenspeicher auf stderr aus |

### Für Entwickler und Tests

| Variable | Wirkung |
|---|---|
| `SUPERPANOPTYCUS_SOFTWARE=1` | SDL-eigener Software-Renderer (statt GPU) – für Tests ohne Grafikkarte, mit `SDL_VIDEODRIVER=dummy` |
| `SUPERPANOPTYCUS_WARP=n` | Test: vor dem Anzeigen n Ticks vorsimulieren (`SUPERPANOPTYCUS_WARP_STAGE=s` wählt die Karte) |
| `SUPERPANOPTYCUS_SEED=n` | Startwert von `srand()` (Zufall im Spiel: Treffer, Kisten); Karten sind davon unabhängig |
| `SUPERPANOPTYCUS_SIM=n` | keine Oberfläche: `n` Bilder simulieren und Statistik ausgeben |
| `SUPERPANOPTYCUS_SIM_HEROES=n` | bei `SIM`: Anzahl Helden |
| `SUPERPANOPTYCUS_SIM_STAGE=n` | bei `SIM`: Karte, auf der simuliert wird |
| `SUPERPANOPTYCUS_SIM_VERBOSE=1` | bei `SIM`: Zustand je Held ausgeben |
| `SUPERPANOPTYCUS_OFFLINE=s` | tut so, als sei der letzte Spielstand `s` Sekunden alt (Offline-Punkte testen) |
| `SUPERPANOPTYCUS_OFFCATCH=s` | holt beim Start sofort `s` Sekunden Offline-Zeit nach (wie ein Klick auf die Uhr, aber beliebig lang) |
| `SUPERPANOPTYCUS_OFFTEST=Level,Karte,Sekunden` | vergleicht Vollsimulation und Offline-Näherung für einen Helden (Eichung der `OFF_*`-Konstanten in `sim.c`) |
| `SUPERPANOPTYCUS_OFFLINE_ABORT=s` | Offline-Fortschritt nach `s` Sekunden abbrechen |
| `SUPERPANOPTYCUS_OFFLINE_SHOT=datei` | Screenshot während des Offline-Fortschritts |
| `SUPERPANOPTYCUS_QUIT_AFTER=s` | Spiel nach `s` Sekunden beenden |
| `SUPERPANOPTYCUS_SHOT=n`, `SUPERPANOPTYCUS_SHOT_FILE=datei` | Screenshot (BMP) im Engine-Schritt `n` (Standarddatei `shot.bmp`) |
| `SUPERPANOPTYCUS_GFXDUMP=ordner` | jede erzeugte Grafik als `gNN.ppm` ablegen |
| `SUPERPANOPTYCUS_HELP=1` | Skill-Hilfe dauerhaft anzeigen (wie gehaltenes `F1`) |
| `SUPERPANOPTYCUS_SCREEN=hero` oder `m<Reiter>` | direkt in die Vollbild-Ansicht bzw. in den Menü-Reiter mit der Nummer starten (0 Helden … 5 Einstellungen) |
| `SUPERPANOPTYCUS_DEBUG=1` | Entwicklermodus einschalten (wie `--debug` / `debug = 1`) |
| `SUPERPANOPTYCUS_DEBUGKEYS=uk…` | Entwicklermodus einschalten und diese Tasten abspielen (Debug-Tasten gibt es nur im Entwicklermodus): `u` alle Karten freischalten, `k` Gold/Material, `l` Level-Up des aktiven Helden, `0` Karten neu starten |
| `SUPERPANOPTYCUS_TEST_ZOOM="zoom,u0,v0"` | Startzoom der Ansicht |
| `SUPERPANOPTYCUS_EDDEMO`, `_EDTEST`, `_EDVIEW`, `_EDSEL` | Test-Haken des Savegame-Editors (siehe `editor.c`) |

### Vom System gelesen

`HOME`, `XDG_CONFIG_HOME`, `XDG_DATA_HOME` (Linux), `APPDATA` (Windows), `DISPLAY` (X11), `SDL_VIDEODRIVER` (SDL).
