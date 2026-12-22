#!/usr/bin/env bash
# Baut superpanoptycus.apk (Android) aus diesem Repository.
#
# Voraussetzungen: git, JDK 17, Android SDK + NDK (ANDROID_HOME) - lokal einrichten mit `make android-init`
# (legt alles in .toolchain/ ab, wird hier automatisch verwendet). In GitHub Actions
# (ubuntu-latest) ist alles vorhanden - siehe .github/workflows/android.yml.
#
#   ./android/build.sh              -> android/build/superpanoptycus.apk
#   BUILD_TYPE=Debug ./android/build.sh
#
# Optional: SDL_DIR / SDL_IMAGE_DIR auf bereits vorhandene Quellen zeigen lassen
# (sonst werden SDL2 release-2.32.x und SDL2_image release-2.8.x von GitHub geladen).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# projektlokale Toolchain (make android-init), falls vorhanden
source "$ROOT/android/env.sh"
WORK="${WORK:-$ROOT/android/build}"
BUILD_TYPE="${BUILD_TYPE:-Release}"
PROJECT="$WORK/project"
JNI="$PROJECT/app/jni"
ASSETS="$PROJECT/app/src/main/assets"

mkdir -p "$WORK"

# ---- SDL2 + SDL2_image ----
fetch() { # name url ref dir
    if [ -n "${!4:-}" ]; then echo "$1: nutze ${!4}"; return; fi
    local d="$WORK/$1"
    [ -d "$d/.git" ] || git clone --depth 1 --branch "$3" "$2" "$d"
    printf -v "$4" '%s' "$d"
}
SDL_DIR="${SDL_DIR:-}"; SDL_IMAGE_DIR="${SDL_IMAGE_DIR:-}"
fetch SDL2       https://github.com/libsdl-org/SDL.git       release-2.32.x SDL_DIR
fetch SDL2_image https://github.com/libsdl-org/SDL_image.git release-2.8.x  SDL_IMAGE_DIR

# ---- Gradle-Projekt aus der SDL-Vorlage ----
rm -rf "$PROJECT"
cp -r "$SDL_DIR/android-project" "$PROJECT"
rm -rf "$JNI/src" "$PROJECT/app/jni/CMakeLists.txt"
mkdir -p "$JNI/SDL" "$JNI/SDL2_image" "$JNI/src"
(cd "$SDL_DIR"       && tar --exclude=.git -cf - .) | (cd "$JNI/SDL"       && tar xf -)
(cd "$SDL_IMAGE_DIR" && tar --exclude=.git -cf - .) | (cd "$JNI/SDL2_image" && tar xf -)

# unsere Dateien über die Vorlage legen (build.gradle, Manifest, Application.mk, Android.mk, Texte)
cp -r "$ROOT/android/template/." "$PROJECT/"

# ---- Spiel-Quellen ----
cp "$ROOT"/*.c "$ROOT"/*.h "$ROOT"/*.inc "$JNI/src/"

# ---- Daten: data/ landet im APK-Ordner assets/ (gleiche relative Pfade wie am Desktop).
#      Grafiken und Karten werden zur Laufzeit erzeugt.
rm -rf "$ASSETS"
mkdir -p "$ASSETS/data"
for f in craft.dat maps.dat monsters.dat shop.dat strength.dat tiers.dat superpanoptycus.default.conf; do cp "$ROOT/data/$f" "$ASSETS/data/"; done

# ---- Signierschlüssel: Android akzeptiert ein Update nur mit derselben Signatur wie die installierte App.
#      Ist ANDROID_KEYSTORE gesetzt (Pfad zu einer .keystore-Datei, Passwort "android", Alias androiddebugkey),
#      wird sie benutzt (CI: aus dem GitHub-Secret ANDROID_KEYSTORE_BASE64); sonst wie bisher ein neuer Debug-Schlüssel
#      (dann ist ein Update über eine frühere APK nicht möglich).
mkdir -p "$HOME/.android"
if [ -n "${ANDROID_KEYSTORE:-}" ] && [ -f "$ANDROID_KEYSTORE" ]; then
    cp "$ANDROID_KEYSTORE" "$HOME/.android/debug.keystore"
    # prüfen und Fingerabdruck ins Log schreiben (gleich bei jedem Build, wenn der Schlüssel stimmt)
    keytool -list -v -keystore "$ANDROID_KEYSTORE" -alias androiddebugkey -storepass android | grep -E "SHA256|Alias" \
        || { echo "FEHLER: ANDROID_KEYSTORE ist kein gueltiger Schluessel (Passwort android, Alias androiddebugkey)"; exit 1; }
elif [ -n "${ANDROID_KEYSTORE:-}" ]; then
    echo "FEHLER: ANDROID_KEYSTORE=$ANDROID_KEYSTORE ist keine Datei (Secret leer oder falsch kodiert?)"; exit 1
elif [ ! -f "$HOME/.android/debug.keystore" ]; then
    keytool -genkeypair -keystore "$HOME/.android/debug.keystore" -storepass android -keypass android -alias androiddebugkey \
        -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
fi

# ---- versionCode: Minuten seit 1970, steigt mit jedem Build (Android lehnt sonst Updates mit gleichem/kleinerem Code ab) ----
VC="${VERSION_CODE:-$(( $(date +%s) / 60 ))}"
sed -i "s/versionCode [0-9]*/versionCode $VC/" "$PROJECT/app/build.gradle"
sed -i "s/android:versionCode=\"[0-9]*\"/android:versionCode=\"$VC\"/" "$PROJECT/app/src/main/AndroidManifest.xml"

[ "${SKIP_GRADLE:-0}" = 1 ] && { echo "Projekt liegt in $PROJECT (SKIP_GRADLE=1)"; exit 0; }

# ---- bauen ----
cd "$PROJECT"
chmod +x gradlew
./gradlew --no-daemon "assemble$BUILD_TYPE"
lower="$(echo "$BUILD_TYPE" | tr 'A-Z' 'a-z')"
cp "app/build/outputs/apk/$lower/app-$lower.apk" "$WORK/superpanoptycus.apk"
echo "Fertig: $WORK/superpanoptycus.apk"
