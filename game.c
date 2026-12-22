#include "game.h"
#include "sdl_wrapper.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "core.h"
#include "view.h"

#define SAVE_MAGIC     0x50414E37u   /* "PAN7": Item-Strings, Diamanten, Schriftrollen, Shop-Zähler, neues Material */

#define MOUSEBUTTON_Left 1
#define MOUSEBUTTON_Right 2
#define MOUSEBUTTON_Middle 3
#define MOUSEBUTTON_Any 0

static int renderWidth;
static int renderHeight;

/* Die Module werden direkt eingebunden (wie schon maps.c vorher). */
#include "gfx.c"
#include "ui.c"
#include "maps.c"
#include "data.c"
#include "fx.c"
#include "nav.c"
#include "sim.c"
#include "render.c"
#include "screens.c"
#include "godview.c"

/* ================================================================== */
/* Speichern / Laden                                                  */
/* ================================================================== */

typedef struct { unsigned int magic; int stageCount, heroSize, playerSize; } SaveHeader;
typedef struct { long long saveTime; int chapters, perChapter, tail; } SaveHeaderExt;   

static long long gLoadedSaveTime = 0;       /* Zeitpunkt des geladenen Spielstands (0 = unbekannt) */
static int editorMode = 0;

static void SaveGame(void) {
    char tmp[1024]; snprintf(tmp, sizeof tmp, "%s.tmp", PathSave());   /* erst in Temp-Datei, dann umbenennen: kein halber Spielstand bei Abbruch */
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    SaveHeader h = { SAVE_MAGIC, StageCount, (int)sizeof heroes, (int)sizeof player };
    SaveHeaderExt e = { (editorMode && gLoadedSaveTime > 0) ? gLoadedSaveTime : (long long)time(NULL), StoryChapters, StoryMapsPerChapter, StageCount - StoryChapters * StoryMapsPerChapter };
    fwrite(&h, sizeof h, 1, f);
    fwrite(&e, sizeof e, 1, f);
    fwrite(&player, sizeof player, 1, f);
    fwrite(heroes, sizeof heroes, 1, f);
    int werr = ferror(f);
    if (fclose(f) != 0) werr = 1;
    if (werr) { remove(tmp); return; }
#ifdef _WIN32
    remove(PathSave());
#endif
    if (rename(tmp, PathSave()) != 0) remove(tmp);
}

/* Stage-Nummer eines älteren Spielstands (anderer Kartenaufbau) in die heutige umrechnen (-1 = gibt es nicht mehr) */
static int RemapStage(int s, const SaveHeaderExt *e) {
    if (s < 0) return s;
    int oldStory = e->chapters * e->perChapter;
    if (s < oldStory) {
        int c = s / e->perChapter, m = s % e->perChapter;
        if (c >= StoryChapters) return -1;
        return c * StoryMapsPerChapter + m * StoryMapsPerChapter / e->perChapter;
    }
    int k = s - oldStory, oh = e->tail / 2, nt = StageCount - StoryChapters * StoryMapsPerChapter, nh = nt / 2;   /* Tempel zuerst, dann Ruinen */
    int n = k < oh ? k : nh + (k - oh);
    if (k < oh ? n >= nh : n >= nt) return -1;
    return StoryChapters * StoryMapsPerChapter + n;
}

/* liest nur die Rohdaten (player, heroes); 0 bei fehlender/unpassender Datei */
static int LoadSaveRaw(void) {
    FILE *f = fopen(PathSave(), "rb");
    if (!f) return 0;
    SaveHeader h; SaveHeaderExt e;
    int ok = fread(&h, sizeof h, 1, f) == 1 && h.magic == SAVE_MAGIC &&
             h.heroSize == (int)sizeof heroes && (h.playerSize == (int)sizeof player || h.playerSize == PLAYER_LEGACY_SIZE);
    int legacy = ok && h.playerSize == PLAYER_LEGACY_SIZE;      /* älterer Spielstand ohne Offline-Punkte */
    if (ok) ok = fread(&e, sizeof e, 1, f) == 1;
    if (ok) memset(&player, 0, sizeof player);
    ok = ok && fread(&player, (size_t)h.playerSize, 1, f) == 1 && fread(heroes, sizeof heroes, 1, f) == 1;
    if (ok && legacy) player.offPoints = cfg.offline_points_max;
    fclose(f);
    if (!ok) return 0;
    gLoadedSaveTime = e.saveTime;
    if (e.chapters != StoryChapters || e.perChapter != StoryMapsPerChapter || e.tail != StageCount - StoryChapters * StoryMapsPerChapter) {
        unsigned char old[MAX_STAGES]; memcpy(old, player.cleared, sizeof old);
        memset(player.cleared, 0, sizeof player.cleared);
        int oldCount = e.chapters * e.perChapter + e.tail; if (oldCount > MAX_STAGES) oldCount = MAX_STAGES;
        for (int s = 0; s < oldCount; s++) {
            if (!old[s]) continue;
            int n = RemapStage(s, &e);
            if (n < 0) continue;
            player.cleared[n] = 1;
            if (s < e.chapters * e.perChapter)         /* alle Karten bis zur neuen Entsprechung gelten als geschafft */
                for (int m = n - n % StoryMapsPerChapter; m <= n; m++) player.cleared[m] = 1;
        }
        for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) heroes[i].stage = RemapStage(heroes[i].stage, &e);
    }
    return 1;
}

static int LoadGame(void) {
    if (!LoadSaveRaw()) return 0;
    int stageOf[MAX_HEROES], partnerOf[MAX_HEROES];
    for (int i = 0; i < MAX_HEROES; i++) { stageOf[i] = heroes[i].stage; partnerOf[i] = heroes[i].partner; heroes[i].inst = -1; heroes[i].stage = -1; heroes[i].partner = -1; }
    for (int i = 0; i < MAX_HEROES; i++) {
        if (!heroes[i].isHero || stageOf[i] < 0 || heroes[i].inst >= 0) continue;
        int p = partnerOf[i];
        if (p < 0 || !heroes[p].isHero || stageOf[p] != stageOf[i] || heroes[p].inst >= 0) p = -1;
        StartStage(i, stageOf[i], p);
    }
    for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) RecalcHero(i);
    return 1;
}

static void NewGame(void) {
    memset(&player, 0, sizeof player);
    for (int i = 0; i < MAX_HEROES; i++) { memset(&instances[i], 0, sizeof instances[i]); ClearHero(i); }
    player.level = 1; player.gold = cfg.start_gold;
    for (int l = 0; l < LAYOUT_COUNT; l++) for (int c = 0; c < 4; c++) player.layouts[l][c] = -1;
    Item m;
    m = ItemMakeMaterial(MAT_IRON, (int)cfg.start_material); InvAdd(&m);
    int h = CreateHero(CLASS_Knight);
    StartStage(h, 0, -1);
    player.layouts[0][0] = h;
}

/* Gruppiert Helden ohne Platz in der aktuellen Anordnung automatisch ein */
static void SyncLayouts(void) {
    /* neue Helden werden einmalig in ein freies Feld der Anordnung 1 gesetzt; bewusst geleerte Felder bleiben leer */
    static unsigned seen = 0; static int init = 0;
    int *lay = player.layouts[0];
    for (int c = 0; c < 4; c++) if (lay[c] >= 0 && !heroes[lay[c]].isHero) lay[c] = -1;
    for (int h = 0; h < MAX_HEROES; h++) {
        unsigned bit = 1u << h;
        if (!heroes[h].isHero) { seen &= ~bit; continue; }
        if (seen & bit) continue;
        seen |= bit;
        if (!init) continue;
        int shown = 0; for (int c = 0; c < 4; c++) if (lay[c] == h) shown = 1;
        if (shown) continue;
        for (int c = 0; c < 4; c++) if (lay[c] < 0) { lay[c] = h; break; }
    }
    init = 1;
}

/* ================================================================== */
/* Einstellungen                                                      */
/* ================================================================== */

/* Lädt alle Konfigurationsdateien. Rückgabe: Anzahl Fehler (0 = alles in Ordnung). */
int GameLoadConfigs(void) {
    CfgInit();
    if (!CfgLoad(PathConf())) {                                /* fehlt: Vorlage (oder Standardwerte) übernehmen und anlegen */
        CfgLoad(DATA_DIR "/superpanoptycus.default.conf");
        CfgSave(PathConf());
    }
    int errors = LoadItemConfigs(DATA_DIR);
    errors += LoadMonsterConf(DATA_DIR);
    errors += LoadShopConf(DATA_DIR);
    errors += LoadMapsDat(DATA_DIR);
    return errors;
}

static void ApplyDisplaySettings(int force) {
    static int lastVsync = -1, lastFull = -1, lastFps = -1;
    int vs = cfg.vsync != 0, fu = cfg.fullscreen != 0, fp = (int)cfg.max_fps;
    if (force || vs != lastVsync) { SetVSync(vs); lastVsync = vs; }
    if (force || fu != lastFull)  { if (!(force && !fu)) SetFullscreen(fu); lastFull = fu; }
    if (force || fp != lastFps)   { SetFrameLimit(fp); lastFps = fp; }
    MapRenderDistance = (int)cfg.render_distance;
}

static void HandleKey(int key, int *quit) {
    if (key == 0) return;
    Hero *A = heroes[activeHero].isHero ? &heroes[activeHero] : NULL;
    if (key == 27) {                          /* ESC: erst zurück zum Raster, dann beenden */
        if (screen == SCR_GRID) *quit = 1; else { screen = SCR_GRID; pickClass = 0; }
        return;
    }
    if (key == '9') screen = SCR_GRID;
    if (key == 'g') CollectAllChests();
    ScreenKeys(key);
    if (screen == SCR_HERO && A) {
        if (key == '.') activeHero = NextHeroAfter(activeHero, 1);
        if (key == ',') activeHero = NextHeroAfter(activeHero, -1);
        if (key >= '1' && key <= '3') HeroUsePotion(activeHero, key - '1');
        if (key == 'q') HeroUseSkill(activeHero, 0);
        if (key == 'w') HeroUseSkill(activeHero, 1);
        if (key == 'e') HeroUseSkill(activeHero, 2);
        if (key == 'r') HeroUseSkill(activeHero, 3);
        if (key == 'a') { A->autopilotEnabled = !A->autopilotEnabled; A->manualTimer = 0; }
        if (key == 'f') { int n; CollectChests(activeHero, &n); Toast("Kisten von %s eingesammelt", A->name); }
        if (key == 'n') A->autoNext = !A->autoNext;
    }
    if (DebugMode()) {   /* Debug-Tasten nur mit --debug, debug = 1 oder SUPERPANOPTYCUS_DEBUGKEYS */
        if (key == '0') for (int i = 0; i < MAX_HEROES; i++) if (instances[i].used) RestartInstance(i);
        if (key == 'u') { for (int s = 0; s < StageCount; s++) player.cleared[s] = 1; Toast("DEBUG: alle Karten freigeschaltet"); }
        if (key == 'k') {
            player.gold += 1e6; player.level += 5; if (player.level > 100) player.level = 100;
            for (int k = 0; k < MAT_COUNT; k++) { Item m = ItemMakeMaterial(k, 2000); InvAdd(&m); }
            Toast("DEBUG: Gold, Material, Spieler-Level");
        }
        if (key == 'l' && A) { HeroGainXp(activeHero, XpNeeded(A->level)); Toast("DEBUG: Level-Up"); }
    }
}

void GameWindowSize(int *w, int *h) { *w = (int)cfg.window_width; *h = (int)cfg.window_height; }

void GameSetEditor(int on) { editorMode = on; }

#include "editor.c"
#include "livemap.c"

/* Bild auf das Fenster skalieren (wie in der Hauptschleife) */
static void PresentCanvas(int Canvas, const View *view) {
    DrawOutput(0);                       /* Fenstergröße nur mit Fenster als Ziel abfragen (sonst kommt die Größe des Canvas zurück) */
    int ww = WindowWidth(), wh = WindowHeight();
    double sx = (double)ww / ((double)wh * renderWidth / renderHeight);
    double sy = (double)wh / ((double)ww * renderHeight / renderWidth);
    if (sy < sx) sy = 1; else sx = 1;
    int rw = (int)((double)ww / sx), rh = (int)((double)wh / sy);
    ViewRect vr = ViewGetRect(view, ww, wh, rw, rh);
    DrawOutput(0);
    DrawImage(VoidBG, 0, 0, ww, wh);
    DrawImage(Canvas, (int)floor(vr.x + 0.5), (int)floor(vr.y + 0.5), (int)floor(vr.w + 0.5), (int)floor(vr.h + 0.5));
    { static int shot = 0; if (!shot && engineStep > 30000 && getenv("SUPERPANOPTYCUS_OFFLINE_SHOT")) { shot = 1; SaveScreenshot(getenv("SUPERPANOPTYCUS_OFFLINE_SHOT")); } }   /* Test-Hook */
    FlipBuffers();
}

/* Offline-Fortschritt: die Zeit seit dem letzten Speichern (höchstens offline_max_hours) wird gutgeschrieben, standardmäßig
 * als Näherung (OfflineEstimate), mit offline_mode = 0 durch Nachspielen Schritt für Schritt.
 * Eigene Maske ohne Spielansicht (die Karten würden bei dem Tempo nicht nachkommen): Fortschrittsbalken, Zeit,
 * Zusammenfassung der Beute und ein Abbrechen-Knopf (ESC geht auch). */
/* Zusammenfassung des Offline-Fortschritts (Kisten, EXP, Gegner; mit Gold und Heldenaufstiegen, wenn "final") */
static void OfflineSummaryBody(double x, double y, double w, long long kills, int lvl0, int final) {
        UiFill(x + 40, y + 180, w - 80, 3, COL_INK);
        UiText(x + 40, y + 194, 30, COL_INK, "Zusammenfassung");
        double ty = y + 244;
        UiText(x + 40, ty, 22, COL_MUTED, "Kisten (alle Helden)");
        for (int t = 0; t < TIER_COUNT; t++) {
            double cx = x + 40 + (t % 3) * 310, cy = ty + 34 + (t / 3) * 44;
            UiFill(cx, cy, 8, 34, TierColor(t));
            UiTextf(cx + 18, cy + 4, 22, COL_INK, "%s: %lld", TierName(t), gStatChests[t]);
        }
        ty += 34 + 2 * 44 + 24;
        UiTextf(x + 40, ty, 24, COL_INK, "Spieler-EXP: %.0f", gStatPlayerXp);
        UiTextf(x + 40 + 480, ty, 22, COL_MUTED, "Spieler-Level %d%s", player.level, player.level > lvl0 ? " (aufgestiegen)" : "");
        ty += 40;
        UiTextf(x + 40, ty, 24, COL_INK, "Helden-EXP (alle Helden): %.0f", gStatHeroXp);
        ty += 40;
        UiTextf(x + 40, ty, 24, COL_INK, "Besiegte Gegner: %lld", kills);
    if (final) {
        ty += 40;
        UiTextf(x + 40, ty, 24, COL_INK, "Gold: %.0f", gOff.gold);
        UiTextf(x + 40 + 480, ty, 22, COL_MUTED, "Helden-Aufstiege: %d", gOff.heroLevels);
    }
}

static int gOffDialog = 0;        /* 1 = Zusammenfassung wird über dem laufenden Spiel angezeigt, bis sie bestätigt wird */
static void OfflineDialog(int *key) {
    double w = 1000, h = 800, x = (1920 - w) / 2, y = (1080 - h) / 2;
    UiFill(0, 0, 1920, 1080, 0x000000 | 0);        /* (abgedunkelt unten) */
    UiPanel(x, y, w, h);
    UiTextC(960, y + 20, 40, COL_INK, "Offline-Fortschritt");
    int sec = (int)gOff.simSec;
    char buf[200];
    snprintf(buf, sizeof buf, "%dh %02dmin Offline-Zeit nachgeholt", sec / 3600, (sec / 60) % 60);
    UiTextC(960, y + 96, 28, COL_INK, buf);
    UiTextC(960, y + 136, 20, COL_MUTED, gOff.mode ? "Berechnet als Näherung (ohne Level-Aufstieg währenddessen; Aufstiege erst jetzt)" : "Schritt für Schritt nachgespielt");
    OfflineSummaryBody(x, y, w, gOff.kills, player.level - gOff.playerLevels, 1);
    if (UiButtonEx(x + w / 2 - 130, y + h - 90, 260, 60, "Bestätigen", 1, 0xA8E8B0) || *key == 10 || *key == 13 || *key == 27 || *key == ' ') { gOffDialog = 0; *key = 0; }
}

/* Beim Start: die Abwesenheit seit dem letzten Speichern (höchstens offline_max_hours) wird in Offline-Punkte umgerechnet.
 * Sie werden in der Ansicht "Offline" ausgegeben (Schriftrollen-Stunden oder Offline-Zeit nachholen). */
static void OfflineGrantPoints(void) {
    if (gLoadedSaveTime <= 0 || cfg.offline_max_hours <= 0) return;
    double away = difftime(time(NULL), (time_t)gLoadedSaveTime);
    if (away < 60) return;
    double hours = away / 3600.0; if (hours > cfg.offline_max_hours) hours = cfg.offline_max_hours;
    double pts = hours * cfg.offline_points_per_hour, before = player.offPoints;
    player.offPoints += pts;
    if (player.offPoints > cfg.offline_points_max) player.offPoints = cfg.offline_points_max;
    if (player.offPoints < before) player.offPoints = before;          /* (Maximum nachträglich gesenkt: nichts wegnehmen) */
    gLoadedSaveTime = (long long)time(NULL);                            /* nicht ein zweites Mal gutschreiben */
    int sec = (int)away;
    if (player.offPoints > before) Toast("Du warst %dh %02dmin weg: +%.0f Offline-Punkte", sec / 3600, (sec / 60) % 60, player.offPoints - before);
}

/* Holt "simSec" Sekunden Offline-Zeit nach (als Näherung oder Schritt für Schritt, je nach offline_mode) und zeigt die Zusammenfassung.
 * Ohne Schriftrollen-Wirkung und ohne Rucksack-Limit für Kisten. */
static void OfflineCatchup(int Canvas, View *view, double simSec) {
    double gs = cfg.gamespeed; if (gs < 0) gs = 0; if (gs > 1000) gs = 1000;
    double total = simSec * 60.0 * gs, done = 0;
    if (total < 60) return;
    gChestNoLimit = 1; gOffNoScroll = 1;
    if (cfg.offline_mode) { OfflineEstimate(simSec, gs, (long long)time(NULL)); gChestNoLimit = 0; gOffNoScroll = 0; gOffDialog = 1; return; }
    gStatHeroXp = gStatPlayerXp = 0; memset(gStatChests, 0, sizeof gStatChests);
    long long kills0 = player.totalKills; int lvl0 = player.level; double gold0 = player.gold; int hlv0 = 0;
    for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) hlv0 += heroes[i].level;
    MapgenSetSync(1);                                        /* die Simulation braucht die Kollision sofort */
    double tStart = GetTimeSeconds();
    int aborted = 0;
    while (done < total && !aborted && !ShouldQuit()) {
        double t0 = GetTimeSeconds();
        while (done < total && GetTimeSeconds() - t0 < 0.08) {
            gSimNow = 4000000000000LL;                       /* Schriftrollen wirken beim Nachholen nicht */
            for (int i = 0; i < 100 && done < total; i++, done += 1.0) {
                SimStep(); engineStep++;
            }
        }
        MapgenFrame();
        /* Eingabe: Maus auf Canvas-Koordinaten umrechnen */
        DrawOutput(0);
        int ww = WindowWidth(), wh = WindowHeight();
        double sx = (double)ww / ((double)wh * renderWidth / renderHeight), sy = (double)wh / ((double)ww * renderHeight / renderWidth);
        if (sy < sx) sy = 1; else sx = 1;
        int rw = (int)((double)ww / sx), rh = (int)((double)wh / sy);
        ViewClamp(view, ww, wh, rw, rh);                       /* wie in der Hauptschleife: Ansicht an die aktuelle Fenstergröße anpassen */
        ViewRect vr = ViewGetRect(view, ww, wh, rw, rh);
        int rx = (int)floor(vr.x + 0.5), ry = (int)floor(vr.y + 0.5), zw = (int)floor(vr.w + 0.5), zh = (int)floor(vr.h + 0.5);
        int mx = GetMouseX(), my = GetMouseY();
        uiMX = mx < 0 ? -1000 : (int)((double)(mx - rx) / zw * 1920);
        uiMY = my < 0 ? -1000 : (int)((double)(my - ry) / zh * 1080);
        uiClick = GetMousePressed(MOUSEBUTTON_Left) != 0; uiRClick = 0; uiDown = 0; uiWheel = 0; uiClickUsed = 0; uiTipItem = NULL;
        /* Bild */
        DrawOutput(Canvas);
        DrawImageScaled(CanvasBG, 0, 0, 1920, 1080);
        double w = 1000, h = 800, x = (1920 - w) / 2, y = (1080 - h) / 2;
        UiPanel(x, y, w, h);
        UiTextC(960, y + 20, 40, COL_INK, "Offline-Fortschritt");
        double frac = total > 0 ? done / total : 1;
        UiBar(x + 40, y + 84, w - 80, 36, frac, 0x57C257);
        char buf[200];
        double doneSec = done / (60.0 * (gs > 0 ? gs : 1));
        snprintf(buf, sizeof buf, "%d %%  -  %dh %02dmin %02ds von %dh %02dmin nachgespielt", (int)(frac * 100), (int)(doneSec / 3600), ((int)doneSec / 60) % 60, (int)doneSec % 60, (int)(simSec / 3600), ((int)simSec / 60) % 60);
        UiTextC(960, y + 132, 26, COL_INK, buf);
        OfflineSummaryBody(x, y, w, player.totalKills - kills0, lvl0, 0);
        if (UiButtonEx(x + w / 2 - 130, y + h - 90, 260, 60, "Abbrechen", 1, 0xE8B0A8)) aborted = 1;
        UiTextC(960, y + h - 24, 18, COL_MUTED, "ESC = abbrechen");
        PresentCanvas(Canvas, view);
        if (GetKey() == 27) { aborted = 1; ClearKey(); }      /* GetKey liefert die Taste dieses Bildes (keine Warteschlange) */
        if (getenv("SUPERPANOPTYCUS_OFFLINE_ABORT") && GetTimeSeconds() - tStart > atof(getenv("SUPERPANOPTYCUS_OFFLINE_ABORT"))) aborted = 1;   /* Test-Hook */
    }
    MapgenSetSync(0);
    gSimNow = 0; gChestNoLimit = 0; gOffNoScroll = 0;
    { int hlv1 = 0; for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) hlv1 += heroes[i].level;
      memset(&gOff, 0, sizeof gOff); gOff.kills = player.totalKills - kills0; gOff.gold = player.gold - gold0; gOff.heroLevels = hlv1 - hlv0;
      gOff.playerLevels = player.level - lvl0; gOff.simSec = done / (60.0 * (gs > 0 ? gs : 1)); gOffDialog = !aborted || done > 0; }
    for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) heroes[i].focus = -1;
}

void GameMain(void) {
    engineStep = 0;
    InitMaps();
    renderHeight = (int)cfg.render_height;
    if (renderHeight < 200) renderHeight = 200;
    ApplyDisplaySettings(1);
    renderWidth = renderHeight * 16 / 9;
    scale = (double)renderHeight / 1080.0;

    int Canvas = CreateImage(renderWidth, renderHeight);
    int heroCanvas[4];
    if (Canvas == 0) return;
    for (int i = 0; i < 4; i++) { heroCanvas[i] = CreateImage(renderWidth, renderHeight); if (!heroCanvas[i]) return; }
    /* 4x4-Anordnung: 16 kleine Zeichenflächen in der Größe einer Kachel */
    /* (nur mit --debug; die Flächen werden erst bei der ersten 4x4-Ansicht angelegt, siehe DrawHeroMini) */
    if (LoadTextures() == 0) return;

    srand(getenv("SUPERPANOPTYCUS_SEED") ? (unsigned)atoi(getenv("SUPERPANOPTYCUS_SEED")) : (unsigned)time(NULL));
    if (editorMode) { EditorMain(Canvas); return; }
    /* Alle Laufzeitdaten zuruecksetzen: unter Android bleibt der Prozess (und damit alle static-Variablen) nach dem
     * Beenden der Activity oft erhalten; alte Instanzen wuerden sonst als "Leichen" weiterlaufen und Slots belegen. */
    memset(instances, 0, sizeof instances); memset(projectiles, 0, sizeof projectiles);
    memset(floatTexts, 0, sizeof floatTexts); memset(fxs, 0, sizeof fxs);
    for (int i = 0; i < MAX_HEROES; i++) ClearHero(i);
    memset(&player, 0, sizeof player);
    if (!LoadGame()) NewGame();
    if (HeroCount() == 0) NewGame();
    SyncLayouts();
    activeHero = FirstHero();
    selHero = activeHero;
    screen = SCR_GRID;
    int quit = 0;
    double simAcc = 0, lastTime = GetTimeSeconds();
    time_t lastSave = time(NULL);
    View view; ViewReset(&view);
    double lastTime0 = GetTimeSeconds();
    if (getenv("SUPERPANOPTYCUS_OFFLINE") && !getenv("SUPERPANOPTYCUS_SIM")) gLoadedSaveTime = (long long)time(NULL) - atoll(getenv("SUPERPANOPTYCUS_OFFLINE"));   /* Test-Hook */
    if (!getenv("SUPERPANOPTYCUS_SIM")) OfflineGrantPoints();
    if (getenv("SUPERPANOPTYCUS_OFFCATCH") && !getenv("SUPERPANOPTYCUS_SIM")) OfflineCatchup(Canvas, &view, atof(getenv("SUPERPANOPTYCUS_OFFCATCH")));   /* Test-Hook */
    if (getenv("SUPERPANOPTYCUS_TEST_ZOOM")) sscanf(getenv("SUPERPANOPTYCUS_TEST_ZOOM"), "%lf,%lf,%lf", &view.zoom, &view.u0, &view.v0);   /* Test-Hook: Startansicht */
    SetPauseCallback(SaveGame);                               /* App im Hintergrund (Android): sofort speichern */

    /* Test-Hooks (Umgebungsvariablen) */
    if (getenv("SUPERPANOPTYCUS_OFFTEST")) {          /* Eichung der Offline-Näherung: "Heldenlevel,Karte,Sekunden" -> Näherung und volle Simulation vergleichen */
        int L = 1, st = 0; double secs = 3600;
        sscanf(getenv("SUPERPANOPTYCUS_OFFTEST"), "%d,%d,%lf", &L, &st, &secs);
        NewGame();
        for (int i = 0; i < StageCount; i++) player.cleared[i] = 1;
        heroes[0].level = L; heroes[0].xp = 0; RecalcHero(0); heroes[0].hp = heroes[0].hpMax; HeroAutoAssignSkills(0);
        StartStage(0, st, -1);
        MapgenSetSync(1);
        for (int i = 0; i < 600; i++) SimStep();                       /* kurz einspielen */
        static Player pSave; static Hero hSave[MAX_HEROES]; memcpy(&pSave, &player, sizeof pSave); memcpy(hSave, heroes, sizeof hSave);
        const char *nm[2] = { "sim", "est" };
        for (int mode = 0; mode < 2; mode++) {
            for (int rep = 0; rep < (mode ? 3 : 1); rep++) {
                memcpy(&player, &pSave, sizeof pSave); memcpy(heroes, hSave, sizeof hSave);
                gStatHeroXp = gStatPlayerXp = 0; memset(gStatChests, 0, sizeof gStatChests);
                long long k0 = player.totalKills; double g0 = player.gold; int l0 = heroes[0].level;
                srand(100 + rep);
                if (mode) OfflineEstimate(secs, 1.0, (long long)time(NULL) - (long long)secs);
                else for (long long i = 0; i < (long long)(secs * 60); i++) SimStep();
                long long ch = 0; for (int t = 0; t < TIER_COUNT; t++) ch += gStatChests[t];
                printf("%s L%d st%d %.0fs: kills %lld  gold %.0f  heroXP %.0f  chests %lld  levels +%d  dead %d\n", nm[mode], L, st, secs,
                       player.totalKills - k0, player.gold - g0, gStatHeroXp, ch, heroes[0].level - l0, heroes[0].hp <= 0);
            }
        }
        MapgenSetSync(0);
        return;
    }
    if (getenv("SUPERPANOPTYCUS_SELFTEST")) {                  /* Shop, Verstärkung, Schriftrollen prüfen (Test-Hook) */
        int bad = 0;
#define T(c) do { if (!(c)) { printf("FAIL: %s\n", #c); bad++; } } while (0)
        char err[80];
        T(ShopOfferCount > 20);
        int oFreeStones = -1, oDia = -1, oWing = -1, oScroll = -1, oRing30 = -1, oBag = -1;
        for (int i = 0; i < ShopOfferCount; i++) {
            if (!strcmp(ShopOffers[i].id, "free_stones")) oFreeStones = i;
            if (!strcmp(ShopOffers[i].id, "free_dia_daily")) oDia = i;
            if (!strcmp(ShopOffers[i].id, "wings_magic")) oWing = i;
            if (!strcmp(ShopOffers[i].id, "free_scroll_luck")) oScroll = i;
            if (!strcmp(ShopOffers[i].id, "box_ring_30")) oRing30 = i;
            if (!strcmp(ShopOffers[i].id, "bag_normal")) oBag = i;
        }
        T(oFreeStones >= 0 && oDia >= 0 && oWing >= 0 && oScroll >= 0 && oRing30 >= 0 && oBag >= 0);
        memset(player.inv, 0, sizeof player.inv); player.diamonds = 0;
        T(ShopBuyOffer(oDia, err, sizeof err) && player.diamonds == 1000);
        T(!ShopBuyOffer(oDia, err, sizeof err));                        /* Tageslimit */
        player.dayStamp--; T((ShopCheckPeriods(), ShopBuyOffer(oDia, err, sizeof err)));   /* neuer Tag */
        T(ShopBuyOffer(oFreeStones, err, sizeof err));
        int stones = 0; for (int i = 0; i < MAX_INV; i++) if (ICAT(&player.inv[i]) == CAT_STONE) stones += player.inv[i].value;
        T(stones == 30);
        /* Platzmangel: Inventar fast voll -> Kauf abgelehnt, nichts verändert, Limit nicht verbraucht */
        Item fill = ItemMake(CAT_HELM, 0, 0, 0);
        for (int i = 0; i < MAX_INV; i++) if (ItemIsEmpty(&player.inv[i])) player.inv[i] = fill;
        player.inv[MAX_INV - 1] = (Item){0}; player.inv[MAX_INV - 2] = (Item){0};
        player.diamonds = 1000000;
        T(!ShopBuyOffer(oRing30, err, sizeof err));
        T(ShopOfferLeft(&ShopOffers[oRing30]) == -1 && player.diamonds == 1000000 && InvFreeSlots() == 2);
        T(ShopBuyOffer(oBag, err, sizeof err) && player.diamonds == 1000000 - ShopOffers[oBag].cost);
        /* Savegame-Limit Flügel 4x */
        player.diamonds = 1000000; memset(player.inv, 0, sizeof player.inv);
        for (int i = 0; i < 4; i++) T(ShopBuyOffer(oWing, err, sizeof err));
        T(!ShopBuyOffer(oWing, err, sizeof err));
        /* Schriftrolle */
        T(ShopBuyOffer(oScroll, err, sizeof err));
        int si = -1; for (int i = 0; i < MAX_INV; i++) if (ICAT(&player.inv[i]) == CAT_SCROLL) si = i;
        T(si >= 0 && !ScrollActive(SCR_LUCK));
        T(UseScroll(si) && ScrollActive(SCR_LUCK));
        long long u1 = player.scrollUntil[SCR_LUCK];
        { Item s2 = ItemMakeStack(CAT_SCROLL, 0, SCR_LUCK, 1); InvAdd(&s2); for (int i = 0; i < MAX_INV; i++) if (ICAT(&player.inv[i]) == CAT_SCROLL) si = i; UseScroll(si); }
        T(player.scrollUntil[SCR_LUCK] - u1 == (long long)(cfg.scroll_hours * 3600));
        gSimNow = player.scrollUntil[SCR_LUCK] + 1; T(!ScrollActive(SCR_LUCK)); gSimNow = player.scrollUntil[SCR_LUCK] - 1; T(ScrollActive(SCR_LUCK)); gSimNow = 0;
        T(ChestChance(TIER_NORMAL) == 1.0 || ChestChance(TIER_NORMAL) > 1.0 / TierChestDenominator(TIER_NORMAL));
        /* Verstärkung */
        memset(player.inv, 0, sizeof player.inv);
        Item w = ItemMake(CAT_WEAPON, TIER_NORMAL, 0, 0);
        T(UpgradeItemPtr(&w) == UP_NO);                                 /* kein Stein */
        Item st = ItemMakeStack(CAT_STONE, TIER_MAGIC, STONE_WEAPON, 50); InvAdd(&st);
        T(UpgradeItemPtr(&w) == UP_NO);                                 /* falsche Stufe */
        st = ItemMakeStack(CAT_STONE, TIER_NORMAL, STONE_WEAPON, 1000); InvAdd(&st);
        for (int i = 0; i < 3; i++) T(UpgradeItemPtr(&w) == UP_OK);     /* 0..3 = 100 % */
        T(w.value == 3);
        int ok = 0, fail = 0; w.value = 19;
        for (int i = 0; i < 900 && w.value < 20; i++) { int r = UpgradeItemPtr(&w); if (r == UP_OK) ok++; else fail++; }
        T(w.value >= 20 && fail > 0);
        T(InvStoneCount(STONE_WEAPON, TIER_NORMAL) == 1000 - 3 - ok - fail);
        /* Herstellen und Zerlegen */
        memset(player.inv, 0, sizeof player.inv); player.gold = 1000;
        { Item fe = ItemMakeMaterial(MAT_IRON, 5); InvAdd(&fe); }
        int rc = -1; for (int i = 0; i < CraftRecipeCount; i++) if (CraftRecipes[i].group == CG_WEAPON && CraftRecipes[i].tier == TIER_NORMAL && CraftRecipes[i].level == 1) rc = i;
        T(rc >= 0 && CraftRecipeDo(rc, CLASS_Knight));
        T(player.gold == 900 && InvCountItem(&(Item){ .id = "iron" }) == 3);
        T(!CraftRecipeDo(rc + 100000, 0));
        int wi = -1; for (int i = 0; i < MAX_INV; i++) if (ICAT(&player.inv[i]) == CAT_WEAPON) wi = i;
        T(wi >= 0 && DisassembleItem(wi) && player.gold == 1900 && InvCountItem(&(Item){ .id = "iron" }) == 4 && InvStoneCount(STONE_WEAPON, TIER_NORMAL) == 1);
        /* Auto-Zerlegen beim Kistenöffnen */
        { int h = FirstHero(); memset(player.inv, 0, sizeof player.inv);
          if (h < 0) h = CreateHero(CLASS_Knight);
          memset(heroes[h].chests, 0, sizeof heroes[h].chests); heroes[h].chests[TIER_NORMAL] = 5; heroes[h].chestLevel[TIER_NORMAL] = 3; player.autoDisMask = 1u << TIER_NORMAL; gAutoDisCount = 0;
          double ip = cfg.chest_item_percent; cfg.chest_item_percent = 100;     /* jede Kiste enthält ein Item */
          int n = 0, got = CollectChests(h, &n);
          T(got == 5 && gAutoDisCount > 0 && heroes[h].chests[TIER_NORMAL] == 0);
          int gear = 0; for (int i = 0; i < MAX_INV; i++) { int c = ICAT(&player.inv[i]); if (!ItemIsEmpty(&player.inv[i]) && c != CAT_MATERIAL && c != CAT_STONE) gear++; }
          T(gear == 0);
          cfg.chest_item_percent = ip; player.autoDisMask = 0; }
        printf(bad ? "SELFTEST: %d FEHLER\n" : "SELFTEST OK\n", bad);
        return;
    }
    if (getenv("SUPERPANOPTYCUS_SIM")) {                       /* nur simulieren, dann Statistik ausgeben */
        long frames = atol(getenv("SUPERPANOPTYCUS_SIM"));
        if (getenv("SUPERPANOPTYCUS_SIM_HEROES")) {
            int n = atoi(getenv("SUPERPANOPTYCUS_SIM_HEROES"));
            player.level = 100;
            for (int c = 1; c < n && c < CLASS_COUNT; c++) { int h = CreateHero(c); if (h >= 0) StartStage(h, 0, -1); }
        }
        if (getenv("SUPERPANOPTYCUS_SIM_STAGE")) { int hs = FirstHero(); memset(player.cleared, 1, sizeof player.cleared); StartStage(hs, atoi(getenv("SUPERPANOPTYCUS_SIM_STAGE")), -1); heroes[hs].level = 100; RecalcHero(hs); heroes[hs].hp = heroes[hs].hpMax; }
        for (long f = 0; f < frames; f++) {
            SimStep(); engineStep++;
            if (f % 36000 == 35999 || f == frames - 1) {
                printf("-- %ld min --  Spieler Lv %d, Gold %.0f, Kills %lld, geschafft:", (long)((f + 1) / 3600), player.level, player.gold, player.totalKills);
                int cl = 0; for (int s = 0; s < StageCount; s++) cl += player.cleared[s]; printf(" %d\n", cl);
                for (int h = 0; h < MAX_HEROES; h++) if (heroes[h].isHero)
                    printf("  %-14s Lv %3d  Karte %-24s Kisten %2d  Kills %lld  HP %.0f/%.0f\n", heroes[h].name, heroes[h].level,
                           heroes[h].stage >= 0 ? Stages[heroes[h].stage].name : "-", HeroChestTotal(h), heroes[h].kills, heroes[h].hp, heroes[h].hpMax);
                if (getenv("SUPERPANOPTYCUS_SIM_VERBOSE")) for (int h = 0; h < MAX_HEROES; h++) if (heroes[h].isHero && heroes[h].inst >= 0) {
                    int alive = 0; for (int m = 0; m < instances[heroes[h].inst].nMon; m++) alive += instances[heroes[h].inst].mon[m].alive;
                    printf("    coll %d tile %d\n", getMapCollision((int)heroes[h].x,(int)heroes[h].y), MapgenTileAt((int)heroes[h].x,(int)heroes[h].y)); printf("    %s pos %.0f,%.0f wp %d/%d alive %d state %d walking %d retreat %d atk %d skill %d\n", heroes[h].name, heroes[h].x, heroes[h].y,
                           heroes[h].waypoint, Templates[Stages[heroes[h].stage].tmpl].nNode, alive, instances[heroes[h].inst].state, heroes[h].walking, heroes[h].retreat, heroes[h].attacking, heroes[h].skilling);
                }
            }
        }
        return;
    }
    if (getenv("SUPERPANOPTYCUS_WARP")) {                      /* Test-Hook: vor dem Anzeigen vorsimulieren (optional andere Karte) */
        if (getenv("SUPERPANOPTYCUS_WARP_STAGE")) { int hs = FirstHero(); memset(player.cleared, 1, sizeof player.cleared); StartStage(hs, atoi(getenv("SUPERPANOPTYCUS_WARP_STAGE")), -1); heroes[hs].level = 100; RecalcHero(hs); heroes[hs].hp = heroes[hs].hpMax; }
        for (long f = atol(getenv("SUPERPANOPTYCUS_WARP")); f > 0; f--) { SimStep(); engineStep++; }
    }
    if (getenv("SUPERPANOPTYCUS_DEBUGKEYS") || (getenv("SUPERPANOPTYCUS_DEBUG") && atoi(getenv("SUPERPANOPTYCUS_DEBUG")))) gDebugFlag = 1;   /* Entwicklermodus per Umgebungsvariable */
    if (getenv("SUPERPANOPTYCUS_SCREEN")) {
        const char *sc = getenv("SUPERPANOPTYCUS_SCREEN");
        if (!strcmp(sc, "hero")) screen = SCR_HERO;
        else if (sc[0] == 'm') { screen = SCR_MENU; menuTab = atoi(sc + 1); }
        else if (!strcmp(sc, "grid4")) { screen = SCR_GRID; player.activeLayout = LAYOUT_4X4; }
        else if (!strcmp(sc, "god")) screen = SCR_GOD;
        if (getenv("SUPERPANOPTYCUS_DEBUGKEYS")) for (const char *k = getenv("SUPERPANOPTYCUS_DEBUGKEYS"); *k; k++) HandleKey(*k, &quit);
    }

    while (!ShouldQuit() && !quit) {
        if (gOffPending > 0 && !gOffDialog) { double os = gOffPending; gOffPending = 0; OfflineCatchup(Canvas, &view, os); }   /* Klick auf "Offline-Zeit nachholen" */
        /* ---- Eingabe (logische Koordinaten 1920x1080) ---- */
        int ww = WindowWidth(), wh = WindowHeight();
        double sx = (double)ww / ((double)wh * renderWidth / renderHeight);
        double sy = (double)wh / ((double)ww * renderHeight / renderWidth);
        if (sy < sx) sy = 1; else sx = 1;
        int rw = (int)((double)ww / sx), rh = (int)((double)wh / sy);
        /* Zwei-Finger-Geste: Zoom/Verschieben der Gesamtansicht (nur hineinzoomen, Ränder bleiben außen) */
        { double ratio, c0x, c0y, c1x, c1y;
          if (GetPinchGesture(&ratio, &c0x, &c0y, &c1x, &c1y)) ViewApplyGesture(&view, ww, wh, rw, rh, ratio, c0x, c0y, c1x, c1y);
          ViewClamp(&view, ww, wh, rw, rh); }
        ViewRect vr = ViewGetRect(&view, ww, wh, rw, rh);
        int rx = (int)floor(vr.x + 0.5), ry = (int)floor(vr.y + 0.5);
        int zw = (int)floor(vr.w + 0.5), zh = (int)floor(vr.h + 0.5);
        int mx = GetMouseX(), my = GetMouseY();
        uiMX = mx < 0 ? -1000 : (int)((double)(mx - rx) / zw * 1920);
        uiMY = my < 0 ? -1000 : (int)((double)(my - ry) / zh * 1080);
        uiClick = GetMousePressed(MOUSEBUTTON_Left) != 0;
        uiRClick = GetMousePressed(MOUSEBUTTON_Right) != 0;
        uiDown = GetMouseIsPressed(MOUSEBUTTON_Left) != 0;
        uiWheel = GetMouseWheel();
        uiClickUsed = 0;
        uiTipItem = NULL;
        int key = GetKey();
        int dlgKey = 0, sMX = uiMX, sMY = uiMY, sCl = uiClick, sRCl = uiRClick, sDn = uiDown, sWh = uiWheel;
        if (gOffDialog) { dlgKey = key; key = 0; uiMX = uiMY = -1000; uiClick = uiRClick = uiDown = 0; uiWheel = 0; }   /* Dialog fängt alle Eingaben ab */
        UiFrameInput(&key);
        SetTextInput(uiFocus != 0);                               /* Bildschirmtastatur nur bei aktivem Eingabefeld */
        HandleKey(key, &quit);

        /* ---- Simulation ---- */
        ApplyDisplaySettings(0);
        /* Simulation läuft intern mit 60 Schritten pro Sekunde (mal Spielgeschwindigkeit),
         * unabhängig von der Bildrate: je Frame 60 / Bildrate Schritte (gemessene Frame-Zeit) */
        double now = GetTimeSeconds(), dt = now - lastTime; lastTime = now;
        if (dt < 0.0005) dt = 0.0005;
        if (dt > 0.25) dt = 0.25;                                 /* nach Pausen/Ruckeln nicht aufholen */
        double gs = cfg.gamespeed; if (gs < 0) gs = 0; if (gs > 1000) gs = 1000;
        simAcc += gs * 60.0 * dt;
        for (int st = 0; simAcc >= 1.0 && st < 1000; st++, simAcc -= 1.0) {
            SimStep();
        }
        if (simAcc > 2.0 + gs * 15.0) simAcc = 2.0 + gs * 15.0;
        if (time(NULL) - lastSave >= (time_t)cfg.autosave_seconds) { SaveGame(); lastSave = time(NULL); }
        SyncLayouts();
        MapgenFrame();
        if (!heroes[activeHero].isHero) activeHero = FirstHero();

        if (getenv("SUPERPANOPTYCUS_QUIT_AFTER") && now - lastTime0 > atof(getenv("SUPERPANOPTYCUS_QUIT_AFTER"))) quit = 1;   /* Test-Hook */
        if (getenv("SUPERPANOPTYCUS_FPS")) { static int fr = 0; static double t0 = 0; static double simT = 0; fr++; if (now - t0 > 2) { fprintf(stderr, "fps %.1f  simacc %.1f  chunks pending %d mem %ld\n", fr / (now - t0), simAcc, MapgenPending(), (long)MapgenMemoryUsed()); fr = 0; t0 = now; } (void)simT; }
        /* ---- Zeichnen ---- */
        if (screen == SCR_GOD && !DebugMode()) screen = SCR_GRID;   /* God-View nur mit --debug */
        DrawOutput(Canvas);
        if (screen == SCR_HERO && heroes[activeHero].isHero) {
            DrawHeroView(Canvas, activeHero, 1.0);
            DrawOutput(Canvas);
            if (!gOffDialog) HeroScreenInput(activeHero);
        } else if (screen == SCR_GRID) {
            DrawImageScaled(CanvasBG, 0, 0, 1920, 1080);
            GridScreen(heroCanvas, Canvas);
            DrawNavBar(1);
        } else if (screen == SCR_GOD && DebugMode()) {
            GodViewScreen();
            DrawNavBar(1);
        } else {
            MenuScreen();
            DrawNavBar(1);
        }
        if (gOffDialog) { uiMX = sMX; uiMY = sMY; uiClick = sCl; uiRClick = sRCl; uiDown = sDn; uiWheel = sWh; uiBlock = 0; uiClickUsed = 0; uiTipItem = NULL; OfflineDialog(&dlgKey); }
        if (KeyHeldF1() || getenv("SUPERPANOPTYCUS_HELP")) DrawSkillHelp(heroes[activeHero].isHero ? heroes[activeHero].class : -1);
        DrawToast();
        UiDrawTooltip();

        /* ---- auf das Fenster skalieren ---- */
        DrawOutput(0);
        DrawImage(VoidBG, 0, 0, ww, wh);
        DrawImage(Canvas, rx, ry, zw, zh);
        static int shotDone = 0;
        if (getenv("SUPERPANOPTYCUS_SHOT") && !shotDone && engineStep >= atoi(getenv("SUPERPANOPTYCUS_SHOT"))) {
            shotDone = 1;
            SaveScreenshot(getenv("SUPERPANOPTYCUS_SHOT_FILE") ? getenv("SUPERPANOPTYCUS_SHOT_FILE") : "shot.bmp");
        }
        FlipBuffers();
        engineStep++;
    }
    SaveGame();
    ShutdownMaps();
}
