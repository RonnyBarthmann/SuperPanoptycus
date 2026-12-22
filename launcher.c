/* ==================================================================
 * SuperPanoptycus-Launcher: ein kleines Hauptmenü, das das Spiel (oder dessen Werkzeuge) als eigenen Prozess startet.
 *
 * - Benutzt dieselbe Plattformschicht (sdl_wrapper) und dieselben UI-Bausteine (ui.c) wie das Spiel.
 * - Alle Parameter, die dem Launcher übergeben werden, gehen an das gestartete Programm weiter
 *   (z. B. --local); "Spiel starten (software)" hängt zusätzlich --software an, "Savegame Editor" --editor
 *   und "Map-Vorschau" --livemap.
 * - Beim Start eines Programms schließt der Launcher sein Fenster, wartet im Hintergrund auf das Ende des
 *   Programms und öffnet sein Fenster danach wieder. (UEFI: währenddessen wird nichts gezeichnet.)
 * - Fenstergröße und Vollbild kommen aus der Konfiguration des Spiels (superpanoptycus.conf).
 * - Eigene Konfiguration: launcher.conf neben superpanoptycus.conf, genau zwei Zeilen:
 *       Zeile 1: zusätzliche Parameter       (z. B.  --debug --touch)
 *       Zeile 2: zusätzliche Umgebungsvariablen (z. B.  SUPERPANOPTYCUS_SEED=5 SDL_VIDEODRIVER=x11)
 *   Beide gelten für jedes gestartete Programm. Anführungszeichen ("...") fassen Werte mit Leerzeichen zusammen.
 * - Die Knöpfe "Savegame Editor" und "Map-Vorschau" gibt es nur im Entwicklermodus (debug = 1 in der Konfiguration,
 *   Umgebungsvariable SUPERPANOPTYCUS_DEBUG, Parameter --debug) und im UEFI-Port.
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"      /* ui.c / gfx.c enthalten mehr, als der Launcher braucht */
#endif
#include "game.h"
#include "sdl_wrapper.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#ifndef SUPERPANOPTYCUS_UEFI
#include <errno.h>
#endif

#include "core.h"
#include "view.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOUSER
#define NOGDI
#include <windows.h>
#elif !defined(SUPERPANOPTYCUS_UEFI)
#include <unistd.h>
#include <sys/wait.h>
#endif

#define MOUSEBUTTON_Left 1
#define MOUSEBUTTON_Right 2

static int renderWidth = 1920;
static int renderHeight = 1080;

#include "gfx.c"
#include "ui.c"

/* ---------------------------------------------------------------- */
/* Parameter und Umgebungsvariablen                                  */
/* ---------------------------------------------------------------- */

#define MAX_ARGS 64
#define MAX_ARG_LEN 512

typedef struct { char v[MAX_ARGS][MAX_ARG_LEN]; int n; } ArgList;

/* zerlegt eine Zeile in Wörter (Leerzeichen trennen, "..." fasst zusammen) */
static void SplitWords(const char *line, ArgList *out) {
    const char *p = line;
    while (*p && out->n < MAX_ARGS) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        char *d = out->v[out->n]; int k = 0, q = 0;
        while (*p && (q || (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n'))) {
            if (*p == '"') { q = !q; p++; continue; }
            if (k < MAX_ARG_LEN - 1) d[k++] = *p;
            p++;
        }
        d[k] = 0; out->n++;
    }
}

static ArgList gPassArgs;        /* Parameter des Launchers (ohne Programmname) */
static ArgList gCfgArgs;         /* Zeile 1 der launcher.conf */
static ArgList gCfgEnv;          /* Zeile 2 der launcher.conf (NAME=Wert) */
static char    gLauncherConf[700];
static char    gSelf[700];       /* Pfad des Launchers (argv[0]) */
static int     gLocal = 0, gSoftware = 0;

static void LoadLauncherConf(void) {
    const char *pc = PathConf();
    size_t n = strlen(pc);
    const char *tail = "superpanoptycus.conf";
    size_t tl = strlen(tail);
    if (n >= tl && !strcmp(pc + n - tl, tail)) snprintf(gLauncherConf, sizeof gLauncherConf, "%.*slauncher.conf", (int)(n - tl), pc);
    else snprintf(gLauncherConf, sizeof gLauncherConf, "%s.launcher", pc);
    FILE *f = fopen(gLauncherConf, "rb");
    if (!f) {                                               /* fehlt: zwei leere Zeilen anlegen */
        f = fopen(gLauncherConf, "wb");
        if (f) { fputs("\n\n", f); fclose(f); }
        return;
    }
    char l1[2048] = "", l2[2048] = "";
    if (fgets(l1, sizeof l1, f)) fgets(l2, sizeof l2, f);
    fclose(f);
    SplitWords(l1, &gCfgArgs);
    SplitWords(l2, &gCfgEnv);
}

/* ---------------------------------------------------------------- */
/* Programm starten                                                  */
/* ---------------------------------------------------------------- */

/* Pfad des Spiels: im Ordner des Launchers, sonst der Name allein (PATH bzw. aktuelles Verzeichnis) */
static void GamePath(char *out, size_t size) {
#ifdef _WIN32
    const char *exe = "superpanoptycus.exe";
#else
    const char *exe = "superpanoptycus";
#endif
    const char *slash = NULL;
    for (const char *p = gSelf; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    if (slash) snprintf(out, size, "%.*s%s", (int)(slash - gSelf + 1), gSelf, exe);
    else snprintf(out, size, "./%s", exe);
}

#ifdef SUPERPANOPTYCUS_UEFI
/* UEFI: das Spiel ist ein eigenes Programm auf demselben Datenträger (efi/efi_start.c) */
extern int efi_run_child(const char *args);
extern void efi_store_create(void);
extern void efi_store_destroy(void);
extern void efi_launcher_suspend(void);
extern void efi_launcher_resume(void);
#endif

/* startet das Spiel mit allen Parametern + "extra" und wartet auf sein Ende; Rückgabe: Exitcode (-1 = Start gescheitert) */
static int RunGame(const char *extra1, const char *extra2) {
    ArgList a; memset(&a, 0, sizeof a);
    for (int i = 0; i < gPassArgs.n && a.n < MAX_ARGS - 3; i++) snprintf(a.v[a.n++], MAX_ARG_LEN, "%s", gPassArgs.v[i]);
    for (int i = 0; i < gCfgArgs.n && a.n < MAX_ARGS - 3; i++) snprintf(a.v[a.n++], MAX_ARG_LEN, "%s", gCfgArgs.v[i]);
    if (extra1 && a.n < MAX_ARGS) snprintf(a.v[a.n++], MAX_ARG_LEN, "%s", extra1);
    if (extra2 && a.n < MAX_ARGS) snprintf(a.v[a.n++], MAX_ARG_LEN, "%s", extra2);
#ifdef SUPERPANOPTYCUS_UEFI
    char line[1024] = "";
    for (int i = 0; i < a.n; i++) { strncat(line, i ? " " : "", sizeof line - strlen(line) - 1); strncat(line, a.v[i], sizeof line - strlen(line) - 1); }
    return efi_run_child(line);
#elif defined(_WIN32)
    char game[800]; GamePath(game, sizeof game);
    char cmd[4096]; snprintf(cmd, sizeof cmd, "\"%s\"", game);
    for (int i = 0; i < a.n; i++) { strncat(cmd, " \"", sizeof cmd - strlen(cmd) - 1); strncat(cmd, a.v[i], sizeof cmd - strlen(cmd) - 1); strncat(cmd, "\"", sizeof cmd - strlen(cmd) - 1); }
    for (int i = 0; i < gCfgEnv.n; i++) _putenv(gCfgEnv.v[i]);       /* wird an das Kindprogramm vererbt */
    STARTUPINFOA si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si; memset(&pi, 0, sizeof pi);
    if (!CreateProcessA(game, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return -1;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    for (int i = 0; i < gCfgEnv.n; i++) { char nm[MAX_ARG_LEN]; snprintf(nm, sizeof nm, "%s", gCfgEnv.v[i]); char *eq = strchr(nm, '='); if (eq) { eq[1] = 0; _putenv(nm); } }
    return (int)code;
#else
    char game[800]; GamePath(game, sizeof game);
    char *argv[MAX_ARGS + 2]; int n = 0;
    argv[n++] = game;
    for (int i = 0; i < a.n; i++) argv[n++] = a.v[i];
    argv[n] = NULL;
    fflush(stdout); fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        for (int i = 0; i < gCfgEnv.n; i++) {
            char nm[MAX_ARG_LEN]; snprintf(nm, sizeof nm, "%s", gCfgEnv.v[i]);
            char *eq = strchr(nm, '=');
            if (eq) { *eq = 0; setenv(nm, eq + 1, 1); }
        }
        execv(game, argv);
        _exit(127);                                         /* Spiel nicht gefunden */
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0 && errno == EINTR) { }
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
#endif
}

/* ---------------------------------------------------------------- */
/* Menü                                                              */
/* ---------------------------------------------------------------- */

enum { ACT_NONE = 0, ACT_GAME, ACT_GAME_SW, ACT_EDITOR, ACT_MAP, ACT_QUIT };

static int LauncherButton(double x, double y, double w, double h, const char *label, double size, unsigned col) {
    int hov = UiHover(x, y, w, h);
    UiFill(x - 3, y - 3, w + 6, h + 6, COL_INK);
    UiFill(x, y, w, h, hov ? Mix(col, 0xFFFFFF, 0.35) : col);
    UiTextC(x + w / 2, y + h / 2 - size * 0.62, size, COL_INK, label);
    if (hov && uiClick && !uiClickUsed) { uiClickUsed = 1; return 1; }
    return 0;
}

static int ShowDebugButtons(void) {
#ifdef SUPERPANOPTYCUS_UEFI
    return 1;
#else
    const char *e = getenv("SUPERPANOPTYCUS_DEBUG");
    return gDebugFlag || cfg.debug != 0 || (e && atoi(e) != 0);
#endif
}

static int MenuFrame(void) {
    int act = ACT_NONE;
    UiFill(0, 0, 1920, 1080, COL_BG);
    UiTextC(960, 110, 96, COL_INK, "SuperPanoptycus");
    UiTextC(960, 240, 28, COL_MUTED, "Idle-RPG");
    if (LauncherButton(260, 330, 700, 150, "Spiel starten", 54, 0xBFE3A8)) act = ACT_GAME;
    if (LauncherButton(980, 330, 700, 150, "Spiel starten (software)", 44, 0xBFE3A8)) act = ACT_GAME_SW;
    int dbg = ShowDebugButtons();
    double y = 560, w = 450, h = 110;
    if (dbg) {
        if (LauncherButton(260, y, w, h, "Savegame Editor", 38, COL_PARCH_D)) act = ACT_EDITOR;
        if (LauncherButton(735, y, w, h, "Map-Vorschau", 38, COL_PARCH_D)) act = ACT_MAP;
        if (LauncherButton(1210, y, w, h, "Beenden", 38, 0xE8B0A8)) act = ACT_QUIT;
    } else {
        if (LauncherButton(735, y, w, h, "Beenden", 38, 0xE8B0A8)) act = ACT_QUIT;
    }
    /* Zusatzangaben aus launcher.conf */
    char info[1200] = "";
    for (int i = 0; i < gPassArgs.n + gCfgArgs.n; i++) {
        const char *s = i < gPassArgs.n ? gPassArgs.v[i] : gCfgArgs.v[i - gPassArgs.n];
        if (strlen(info) + strlen(s) + 2 < sizeof info) { strcat(info, s); strcat(info, " "); }
    }
    if (info[0]) { char b[300]; snprintf(b, sizeof b, "Parameter: %.200s", info); UiTextC(960, 900, 22, COL_MUTED, b); }
    if (gCfgEnv.n) {
        char env[1200] = "";
        for (int i = 0; i < gCfgEnv.n; i++) if (strlen(env) + strlen(gCfgEnv.v[i]) + 2 < sizeof env) { strcat(env, gCfgEnv.v[i]); strcat(env, " "); }
        { char b[300]; snprintf(b, sizeof b, "Umgebung: %.200s", env); UiTextC(960, 934, 22, COL_MUTED, b); }
    }
    UiTextC(960, 1020, 18, COL_MUTED, "Einstellungen dieses Menüs: launcher.conf (Zeile 1: Parameter, Zeile 2: Umgebungsvariablen)");
    return act;
}

/* ---------------------------------------------------------------- */
/* Fenster                                                           */
/* ---------------------------------------------------------------- */

static int gCanvas = 0;

static int OpenWindow(void) {
    int w = (int)cfg.window_width, h = (int)cfg.window_height;
    if (w < 320) w = 320;
    if (h < 200) h = 200;
    SDL_Wrapper_SetSoftwareThreads(cfg.sw_threads);
    if (SDL_Wrapper_Init(w, h, "SuperPanoptycus", gSoftware || cfg.force_software == 1) != 0) return 0;
    if (cfg.fullscreen != 0) SetFullscreen(1);
    SetFrameLimit(60);
    renderWidth = 1920; renderHeight = 1080; scale = 1.0;
    gCanvas = CreateImage(renderWidth, renderHeight);
    if (!gCanvas || !UiInitFont()) return 0;
    return 1;
}

int main(int argc, char **argv) {
    snprintf(gSelf, sizeof gSelf, "%s", argc > 0 ? argv[0] : "launcher");
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--local") || !strcmp(argv[i], "--portable")) gLocal = 1;
        else if (!strcmp(argv[i], "--software")) gSoftware = 1;
        else if (!strcmp(argv[i], "--debug")) gDebugFlag = 1;
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h") || !strcmp(argv[i], "/?")) {
            puts("SuperPanoptycus-Launcher: Hauptmenue, das das Spiel startet. Alle Parameter werden an das Spiel weitergereicht.\n"
                 "Siehe doc/LAUNCHER.md.");
            return 0;
        }
        if (gPassArgs.n < MAX_ARGS) snprintf(gPassArgs.v[gPassArgs.n++], MAX_ARG_LEN, "%s", argv[i]);
    }
    PathsInit(gLocal);
    CfgInit();
    if (!CfgLoad(PathConf())) CfgLoad(DATA_DIR "/superpanoptycus.default.conf");
#ifdef SUPERPANOPTYCUS_UEFI
    efi_store_create();          /* Spielstand/Konfiguration der Kindprogramme bleiben bis zum Beenden des Launchers im RAM */
#endif
    LoadLauncherConf();

    int quit = 0;
    while (!quit) {
        if (!OpenWindow()) { fprintf(stderr, "Fehler: Fenster konnte nicht geoeffnet werden.\n"); SDL_Wrapper_Quit(); return 1; }
        int act = ACT_NONE;
        View view; ViewReset(&view);
        while (!ShouldQuit() && act == ACT_NONE) {
            int ww = WindowWidth(), wh = WindowHeight();
            double sx = (double)ww / ((double)wh * renderWidth / renderHeight);
            double sy = (double)wh / ((double)ww * renderHeight / renderWidth);
            if (sy < sx) sy = 1; else sx = 1;
            int rw = (int)((double)ww / sx), rh = (int)((double)wh / sy);
            ViewRect vr = ViewGetRect(&view, ww, wh, rw, rh);
            int rx = (int)floor(vr.x + 0.5), ry = (int)floor(vr.y + 0.5), zw = (int)floor(vr.w + 0.5), zh = (int)floor(vr.h + 0.5);
            int mx = GetMouseX(), my = GetMouseY();
            uiMX = mx < 0 ? -1000 : (int)((double)(mx - rx) / zw * 1920);
            uiMY = my < 0 ? -1000 : (int)((double)(my - ry) / zh * 1080);
            uiClick = GetMousePressed(MOUSEBUTTON_Left) != 0; uiRClick = 0;
            uiDown = GetMouseIsPressed(MOUSEBUTTON_Left) != 0; uiWheel = 0;
            uiClickUsed = 0; uiBlock = 0;
            int key = GetKey();
            if (key == 27) { act = ACT_QUIT; break; }
            DrawOutput(gCanvas);
            act = MenuFrame();
            { static int fr = 0, fired = 0; fr++;   /* Test-Hooks: Screenshot nach Bild N, automatischer Klick (SUPERPANOPTYCUS_LAUNCH_ACT = 1..5) nach Bild 5 */
              if (getenv("SUPERPANOPTYCUS_LAUNCH_ACT") && fr == 5 && !fired) { fired = 1; act = atoi(getenv("SUPERPANOPTYCUS_LAUNCH_ACT")); }
              if (getenv("SUPERPANOPTYCUS_SHOT") && getenv("SUPERPANOPTYCUS_SHOT_FILE") && fr == atoi(getenv("SUPERPANOPTYCUS_SHOT"))) SaveScreenshot(getenv("SUPERPANOPTYCUS_SHOT_FILE"));
              if (getenv("SUPERPANOPTYCUS_QUIT_AFTER") && fired && fr > 40) act = ACT_QUIT; }
            DrawOutput(0);
            FillRect(0, 0, ww, wh, Col(0x000000));
            DrawImage(gCanvas, rx, ry, zw, zh);
            FlipBuffers();
        }
        if (act == ACT_NONE || act == ACT_QUIT) { quit = 1; SDL_Wrapper_Quit(); break; }
        /* Fenster schließen, Programm laufen lassen, Fenster danach wieder öffnen */
        SDL_Wrapper_Quit();
#ifdef SUPERPANOPTYCUS_UEFI
        efi_launcher_suspend();
#endif
        int rc = RunGame(act == ACT_GAME_SW ? "--software" : act == ACT_EDITOR ? "--editor" : act == ACT_MAP ? "--livemap" : NULL, NULL);
#ifdef SUPERPANOPTYCUS_UEFI
        efi_launcher_resume();
#endif
        if (rc < 0) fprintf(stderr, "Das Spiel konnte nicht gestartet werden (superpanoptycus neben dem Launcher?).\n");
    }
#ifdef SUPERPANOPTYCUS_UEFI
    efi_store_destroy();
#endif
    return 0;
}
