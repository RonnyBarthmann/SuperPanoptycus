# Launcher

`launcher` ist ein kleines Hauptmenü, das das Spiel als eigenen Prozess startet. Es benutzt dieselbe Plattformschicht
(`sdl_wrapper`) und dieselben UI-Bausteine (`ui.c`) wie das Spiel; Quelltext: `launcher.c`.

## Knöpfe

| Knopf | Wirkung |
|-------|---------|
| Spiel starten | startet `superpanoptycus` mit allen Parametern, die dem Launcher übergeben wurden |
| Spiel starten (software) | wie oben, zusätzlich `--software` |
| Savegame Editor | wie oben, zusätzlich `--editor` (nur Entwicklermodus) |
| Map-Vorschau | wie oben, zusätzlich `--livemap` (nur Entwicklermodus) |
| Beenden | schließt den Launcher (auch `Esc`) |

Der **Entwicklermodus** gilt, wenn `debug = 1` in `superpanoptycus.conf` steht, die Umgebungsvariable `SUPERPANOPTYCUS_DEBUG` gesetzt ist,
dem Launcher `--debug` übergeben wurde oder der Launcher für UEFI gebaut ist.

Beim Klick schließt der Launcher sein Fenster, läuft aber im Hintergrund weiter und öffnet das Fenster erneut, sobald das
gestartete Programm beendet ist.

## Konfiguration

Fenstergröße, Vollbild und Software-Renderer kommen aus `superpanoptycus.conf` des Spiels. Der Launcher selbst hat zusätzlich
`launcher.conf` (neben `superpanoptycus.conf`; wird mit zwei leeren Zeilen angelegt) mit genau zwei Zeilen:

1. zusätzliche Parameter, z. B. `--debug --touch`
2. zusätzliche Umgebungsvariablen mit Werten, z. B. `SUPERPANOPTYCUS_SEED=5 SDL_VIDEODRIVER=x11`

Beide Zeilen gelten für jedes gestartete Programm; Werte mit Leerzeichen stehen in Anführungszeichen. `--local` (portabler Modus)
wird wie alle anderen Parameter an das Spiel weitergereicht und gilt auch für den Launcher selbst.

Unter UEFI legt der Launcher außerdem einen gemeinsamen Dateispeicher im RAM an ([UEFI.md](UEFI.md)), damit Spiel und Editor denselben Spielstand sehen.

Der Launcher sucht das Spiel (`superpanoptycus` bzw. `superpanoptycus.exe`) im selben Ordner wie sich selbst.

## Test-Hooks

`SUPERPANOPTYCUS_LAUNCH_ACT=n` klickt nach 5 Bildern automatisch den Knopf Nr. n (1 Spiel, 2 Spiel software, 3 Editor, 4 Map-Vorschau),
`SUPERPANOPTYCUS_SHOT`/`SUPERPANOPTYCUS_SHOT_FILE` machen einen Screenshot (wie beim Spiel).
