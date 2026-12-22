# SuperPanoptycus für Android

Der Android-Port nutzt **denselben C-Code** wie der Desktop (SDL2 läuft auch unter Android). Der Code liegt als natives Modul
(`libmain.so`) in einer kleinen Android-Studio-/Gradle-Vorlage (`android/template/`). Unterschiede im Quelltext sind mit
`#ifdef __ANDROID__` abgesichert.

## 1. Bauen

Die APK `superpanoptycus.apk` entsteht entweder automatisch per GitHub Actions oder lokal:

```
make android-init          # einmalig: JDK 17 + Android SDK/NDK nach .toolchain/ laden (ca. 2 GB, nur Linux)
make android               # -> android/build/superpanoptycus.apk   (BUILD_TYPE=Debug make android für Debug)
```

* `make android` richtet die Toolchain bei Bedarf selbst ein, sofern keine eigene (`ANDROID_HOME`) gesetzt ist.
  Alternativ direkt `./android/build.sh` mit vorhandenem JDK 17 und Android SDK/NDK. Benötigt werden `git`, `curl`, `tar`, `unzip`.
* SDL2 (release-2.32.x) und SDL2_image (release-2.8.x, mit stb_image, ohne weitere Abhängigkeiten) werden von GitHub geladen
  (`SDL_DIR`/`SDL_IMAGE_DIR` können auf vorhandene Quellen zeigen).
* `android/build.sh` kopiert alle `*.c`, `*.h`, `*.inc` in `jni/src` und `data/` nach `assets/data`; **`android/template/app/jni/src/Android.mk`
  listet die zu übersetzenden Quelldateien ausdrücklich auf** – eine neue eigenständige `.c`-Datei muss dort eingetragen werden.
* Die APK ist mit dem **Debug-Schlüssel** signiert und direkt installierbar (Installation aus unbekannten Quellen erlauben).
* Das normale `make` baut weiterhin die Linux-Version.
* **GitHub Actions:** `.github/workflows/android.yml` baut bei jedem Push auf `main`/`master` (oder manuell unter
  *Actions → Android APK → Run workflow*) und legt `superpanoptycus-apk` als Artifact ab.
* Architekturen: `arm64-v8a`, `armeabi-v7a`, `x86_64`, `x86` (`app/build.gradle`, `jni/Application.mk`); `minSdk 24`, `targetSdk 35`.

Die APK enthält **keine** Dokumentation (`doc/`); sie steht nur in den Desktop-Paketen und im Repository.

## 2. Java-Teil

`android/template/app/src/main/java/de/ronnybarthmann/superpanoptycus/` enthält `GameActivity` und `EditorActivity` (beide erweitern
`SDLActivity`, laden `SDL2`, `SDL2_image`, `main`). Der Editor startet mit `--editor --touch`. Das Manifest verweist auf diese Klassen –
fehlen sie, stürzt die App beim Start sofort mit `ClassNotFoundException` ab. Beide Activities laufen im Querformat
(`sensorLandscape`).

## 3. Unterschiede zum Desktop

### Dateien
* Einstellungen und Spielstand (`superpanoptycus.conf`, `superpanoptycus.dat`) liegen im **App-Speicher** (`SDL_AndroidGetInternalStoragePath`),
  keine Berechtigungen nötig. `--local` gibt es nicht.
* Die Datendateien (`data/*.dat`, `superpanoptycus.default.conf`) liegen als **Assets in der APK**; `ConfLoad` liest sie per `SDL_RWops`
  und stellt sie als `FILE*` bereit (`OpenApkAsset`).
* Beim Wechsel in den Hintergrund wird **sofort gespeichert**.

### Anzeige
* Immer **Vollbild** (`SetFullscreen` hat keine Wirkung), nur Querformat; Zurück-Taste = `Esc` (SDL fängt sie ab).
* Auf Touchscreens werden Maus-Touch-Ereignisse abgeschaltet; Touch wird eigens ausgewertet (siehe unten).
* Karten werden zur Laufzeit in **Chunks** erzeugt (siehe [MAPGEN.md](MAPGEN.md)); die Grafik liegt nur als Textur vor. Den Speicher begrenzt `map_memory_mb`.
* Der direkte X11-Weg des Software-Renderers ist nicht vorhanden; der Software-Renderer (`--software`) nutzt die SDL-Fensteroberfläche.

### Speicher und Datentypen
* Die **Kill-Zähler sind `long long`**, damit sie auch auf 32-Bit-Geräten nicht überlaufen (auf 64 Bit unverändert; bestehende Spielstände
  bleiben gültig). Spielstände sind **zwischen unterschiedlichen ABIs nicht austauschbar**.

### Nicht vorhanden
* Karten-Werkzeuge (`--mapview`, `--dumpmaps`; `livemap.c` ist mit `#ifndef __ANDROID__` ausgeklammert).
* Tastenkürzel ohne Gegenstück auf dem Touchscreen (Rechtsklick = Grundangriff/Anlegen, `a`, `n`, Debug-Tasten); Skills, Tränke, Autopilot und
  Menüs sind per Antippen bedienbar.

## 4. Bedienung per Touch

(Die Zwei-Finger-Geste ist nicht Android-spezifisch: Sie funktioniert auf jedem Touchscreen, auch in der Linux-Version.)

* **1 Finger** = linke Maustaste (Antippen = Klick, Halten = weiterlaufen).
* **2 Finger** = die **gesamte Ansicht** zoomen und verschieben (bis 6×, `VIEW_MAX_ZOOM`). Es kann nur hineingezoomt werden; die Ränder
  wandern nie in den Bildschirm. Ganz herauszoomen = wieder das normale Vollbild. (Rechenlogik: `view.h`, Test: `make test-view`.)
* **Helden-Reiter:** die Buttons **Ablegen** (gewählter Ausrüstungsplatz) und **Alles ablegen** ersetzen den Rechtsklick; damit lassen sich
  Helden auch ohne Maus entlassen.
* Die **Bildschirmtastatur** erscheint nur, wenn ein Eingabefeld aktiv ist.

## 5. Savegame-Editor

App-Symbol lange drücken → **Savegame-Editor** (App-Shortcut; lässt sich von dort auch auf den Startbildschirm ziehen). Der Editor läuft
als eigene Activity in einem eigenen Prozess (`EditorActivity`, entspricht `--editor --touch`). Spiel und Editor teilen sich den
Spielstand; **beim Start des einen wird der andere beendet** (das Spiel speichert beim Wechsel in den Hintergrund selbst). Ungespeicherte
Editor-Änderungen gehen dabei verloren. Bedienung: [EDITOR.md](EDITOR.md) (Abschnitt „Touch“).
