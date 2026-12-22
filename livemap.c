/* Werkzeuge: --livemap (Live-Vorschau mit Einstellungen für [layout]) und --dumpmaps (alle Karten als PNG).
 * Nur Desktop. (wird von game.c eingebunden)
 *
 * Vorschau: Die Karte wird mit der normalen Chunk-Verwaltung (Threads) in Kartenstücken erzeugt. Jedes fertige Stück wird
 * sofort auf eine Vorschau-Leinwand verkleinert (Mittelwert je d x d Pixel, d = Zweierpotenz, Leinwand <= 2048 px).
 * Ändert sich ein Wert, wird die Chunk-Verwaltung neu gestartet (laufende Aufträge werden verworfen) und alles neu
 * angefordert; die Leinwand bleibt dabei stehen und wird Stück für Stück überschrieben. */

#ifndef __ANDROID__
#include "export.h"

#define LM_SLOT        14
#define LM_EXP_SLOT    15
#define LM_S           512
#define LM_MAXC        2048

static LayoutConf lm, lmPrev;
static int lmVar = 0, lmMode = 0, lmTemplate = 0;
static MapLayout *lmL = NULL;
static int lmRunning = 0;
static unsigned *cvG = NULL, *cvO = NULL, *cvOut = NULL;
static unsigned char *cvC = NULL;
static int cvW = 0, cvH = 0, cvD = 0, cvNcx = 0, cvNcy = 0, cvNDone = 0, cvDirty = 1;
static unsigned char *cvDone = NULL;
static int *cvOrder = NULL;
static int lmCx0 = 0, lmCy0 = 0;
static int lmTex = 0, lmTexW = 0, lmTexH = 0;
static char lmErr[160], lmMsg[200];
static double lmChangeT = 0; static int lmPending = 0;
static int lmNodes = 0, lmSpawns = 0; static double lmPathLen = 0;

static const char *LmStyleName(int s) { return s == MAPSTYLE_TEMPLE ? "temple" : s == MAPSTYLE_RUINS ? "ruins" : "field"; }

/* Name der Gestaltung v (0-9) in diesem Stil: Kapitel-, Tempel- oder Ruinenname aus maps.dat */
static const char *LmVariantName(int style, int v) {
    int kind = style == MAPSTYLE_TEMPLE ? STAGE_TEMPLE : style == MAPSTYLE_RUINS ? STAGE_RUINS : STAGE_STORY;
    for (int i = 0; i < StageCount; i++) {
        if (Stages[i].kind != kind || Stages[i].variant != v) continue;
        return kind == STAGE_STORY ? ChapterNames[Stages[i].chapter] : Stages[i].name;
    }
    return "Variante";
}

/* ---------------- Leinwand ---------------- */

static void CvDefaults(int from) {
    for (int i = from; i < LM_MAXC * LM_MAXC; i++) { cvG[i] = 0xFF181214u; cvO[i] = 0; cvC[i] = 255; }
}

static void CvSetup(int newD, int newW, int newH) {
    if (!cvG) {
        cvG = (unsigned *)malloc((size_t)LM_MAXC * LM_MAXC * 4); cvO = (unsigned *)malloc((size_t)LM_MAXC * LM_MAXC * 4);
        cvC = (unsigned char *)malloc((size_t)LM_MAXC * LM_MAXC); cvOut = (unsigned *)malloc((size_t)LM_MAXC * LM_MAXC * 4);
        CvDefaults(0); cvD = newD; cvW = newW; cvH = newH; return;
    }
    if (newD == cvD) {                       /* gleicher Maßstab: nur neu freigelegte Bereiche leeren */
        for (int y = 0; y < newH; y++) for (int x = 0; x < newW; x++) if (x >= cvW || y >= cvH) { size_t i = (size_t)y * LM_MAXC + x; cvG[i] = 0xFF181214u; cvO[i] = 0; cvC[i] = 255; }
        cvW = newW; cvH = newH; return;
    }
    /* anderer Maßstab: altes Bild als Platzhalter dehnen (Welt-Koordinaten) */
    unsigned *og = (unsigned *)malloc((size_t)cvW * cvH * 4), *oo = (unsigned *)malloc((size_t)cvW * cvH * 4);
    unsigned char *oc = (unsigned char *)malloc((size_t)cvW * cvH);
    for (int y = 0; y < cvH; y++) { memcpy(og + (size_t)y * cvW, cvG + (size_t)y * LM_MAXC, (size_t)cvW * 4); memcpy(oo + (size_t)y * cvW, cvO + (size_t)y * LM_MAXC, (size_t)cvW * 4); memcpy(oc + (size_t)y * cvW, cvC + (size_t)y * LM_MAXC, (size_t)cvW); }
    for (int y = 0; y < newH; y++) for (int x = 0; x < newW; x++) {
        long sx = (long)x * newD / cvD, sy = (long)y * newD / cvD;
        size_t i = (size_t)y * LM_MAXC + x;
        if (sx < cvW && sy < cvH) { size_t s = (size_t)sy * cvW + sx; cvG[i] = og[s]; cvO[i] = oo[s]; cvC[i] = oc[s]; }
        else { cvG[i] = 0xFF181214u; cvO[i] = 0; cvC[i] = 255; }
    }
    free(og); free(oo); free(oc);
    cvD = newD; cvW = newW; cvH = newH;
}

/* fertiges Kartenstück (Hauptthread, aus MapgenFrame): auf die Leinwand verkleinern */
static void LmUpload(MapChunk *c) {
    int lcx = c->cx - lmCx0, lcy = c->cy - lmCy0;
    if (lcx < 0 || lcy < 0 || lcx >= cvNcx || lcy >= cvNcy || !c->ground || cvD <= 0) return;
    int d = cvD, n = LM_S / d, dd = d * d;
    for (int by = 0; by < n; by++) {
        int y = lcy * n + by; if (y >= cvH) break;
        for (int bx = 0; bx < n; bx++) {
            int x = lcx * n + bx; if (x >= cvW) break;
            unsigned sr = 0, sg = 0, sb = 0, orr = 0, og = 0, ob = 0, oa = 0, cb = 0;
            for (int yy = 0; yy < d; yy++) {
                size_t row = (size_t)(by * d + yy) * LM_S + (size_t)bx * d;
                for (int xx = 0; xx < d; xx++) {
                    unsigned p = c->ground[row + xx];
                    sr += p & 255; sg += (p >> 8) & 255; sb += (p >> 16) & 255;
                    if (c->hasOverlay && c->overlay) { unsigned q = c->overlay[row + xx], a = q >> 24; orr += (q & 255) * a; og += ((q >> 8) & 255) * a; ob += ((q >> 16) & 255) * a; oa += a; }
                    if (c->coll) cb += c->coll[row + xx] ? 1 : 0;
                }
            }
            size_t i = (size_t)y * LM_MAXC + x;
            cvG[i] = 0xFF000000u | (sr / dd) | ((sg / dd) << 8) | ((sb / dd) << 16);
            if (oa) cvO[i] = ((oa / dd) << 24) | (orr / oa) | ((og / oa) << 8) | ((ob / oa) << 16); else cvO[i] = 0;
            cvC[i] = (unsigned char)(cb * 255 / dd);
        }
    }
    int idx = lcy * cvNcx + lcx;
    if (!cvDone[idx]) { cvDone[idx] = 1; cvNDone++; }
    cvDirty = 1;
}
static void LmRelease(MapChunk *c) { (void)c; }
static double LmNow(void) { return GetTimeSeconds(); }

static int LmCmpDist(const void *a, const void *b) {
    int ia = *(const int *)a, ib = *(const int *)b;
    double ax = (ia % cvNcx) - cvNcx / 2.0, ay = (ia / cvNcx) - cvNcy / 2.0, bx = (ib % cvNcx) - cvNcx / 2.0, by = (ib / cvNcx) - cvNcy / 2.0;
    double da = ax * ax + ay * ay, db = bx * bx + by * by;
    return da < db ? -1 : da > db;
}

static void LmRebuild(void) {
    lmPending = 0;
    MapLayout *nl = MapgenBuildLayout(&lm);
    if (!nl) { snprintf(lmErr, sizeof lmErr, "Layout nicht erzeugbar (Werte zu extrem, z.B. spacing zu groß für die Kartengröße)"); return; }
    lmErr[0] = 0;
    if (lmRunning) { MapgenStop(); lmRunning = 0; }
    MapgenRegister(LM_SLOT, nl, lm.style, MAPGEN_VARIANTS);
    if (lmL) MapgenFreeLayout(lmL);
    lmL = nl;
    { double sx, sy, dx, dy, len; const double *w; int nw, ns; const MgSpawn *sp; MapgenLayoutInfo(nl, &sx, &sy, &dx, &dy, &w, &nw, &sp, &ns, &len); lmNodes = nw; lmSpawns = ns; lmPathLen = len; }
    int d = 1;
    while ((lm.width + d - 1) / d > LM_MAXC || (lm.height + d - 1) / d > LM_MAXC) d *= 2;
    CvSetup(d, (lm.width + d - 1) / d, (lm.height + d - 1) / d);
    cvNcx = (lm.width + LM_S - 1) / LM_S; cvNcy = (lm.height + LM_S - 1) / LM_S;
    lmCx0 = (int)((long)LM_SLOT * MAP_GRID / LM_S); lmCy0 = (int)((long)lmVar * MAP_GRID / LM_S);
    free(cvDone); free(cvOrder);
    cvDone = (unsigned char *)calloc((size_t)cvNcx * cvNcy, 1); cvOrder = (int *)malloc(sizeof(int) * (size_t)cvNcx * cvNcy);
    for (int i = 0; i < cvNcx * cvNcy; i++) cvOrder[i] = i;
    qsort(cvOrder, (size_t)cvNcx * cvNcy, sizeof(int), LmCmpDist);          /* von der Mitte nach außen */
    cvNDone = 0; cvDirty = 1;
    MapgenSettings s; s.chunkSize = LM_S;
    int w = SDL_GetCPUCount() - 1; if (w < 1) w = 1; if (w > 16) w = 16;
#ifdef SUPERPANOPTYCUS_UEFI
    /* Threads gibt es nur ueber MP-Services; reichen die freien Hilfsprozessoren nicht, erzeugt der Hauptthread die Kacheln */
    { extern int efi_ap_free(void); int aps = efi_ap_free(); if (aps < 2) w = 0; else if (w > aps - 1) w = aps - 1; }
#endif
    s.workers = w; s.memoryMB = 768; s.timeoutSec = 3;
    MapgenHooks h = { LmUpload, LmRelease, LmNow };
    MapgenStart(&s, &h);
    lmRunning = 1;
}

/* ---------------- Ausgabe ---------------- */

static void LmStamp(char *out, size_t n, const char *ext) {
    time_t t = time(NULL); struct tm *tm = localtime(&t);
    char b[40]; strftime(b, sizeof b, "%Y%m%d_%H%M%S", tm);
    snprintf(out, n, "%s.%s", b, ext);
}

static void LmDump(void) {
    char text[1024];
    snprintf(text, sizeof text,
        "[layout]\nname = %s\nstyle = %s\nwidth = %d\nheight = %d\nseed = %u\nspacing = %d\nspine_nodes = %d\nbranches = %d\nbranch_min = %d\nbranch_max = %d\nmonsters = %d\nminibosses = %d\nsecrets = %d\ntour_branches = %d\nplazas = %d\n",
        lm.name, LmStyleName(lm.style), lm.width, lm.height, lm.seed, lm.spacing, lm.spineNodes, lm.branches, lm.branchMin, lm.branchMax, lm.monsters, lm.minibosses, lm.secrets, lm.tourBranches, lm.plazas);
    fputs(text, stdout); fputc('\n', stdout); fflush(stdout);
    char fn[64]; LmStamp(fn, sizeof fn, "txt");
    FILE *f = fopen(fn, "w");
    if (f) { fputs(text, f); fclose(f); snprintf(lmMsg, sizeof lmMsg, "Dump gespeichert: %s", fn); }
    else snprintf(lmMsg, sizeof lmMsg, "Dump: %s konnte nicht geschrieben werden", fn);
}

typedef struct { int variant, mode; char path[64]; volatile int progress, done, result, cancel; SDL_Thread *th; MapLayout *L; } LmExp;
static LmExp *lmExp = NULL;
static int LmExpMain(void *a) {
    LmExp *e = (LmExp *)a;
    e->result = ExportMap(LM_EXP_SLOT, e->variant, e->mode, e->path, 0, &e->progress, &e->cancel);
    e->done = 1;
    return 0;
}
static void LmExpStart(void) {
    if (lmExp) return;
    MapLayout *l = MapgenBuildLayout(&lm);
    if (!l) { snprintf(lmMsg, sizeof lmMsg, "Export nicht möglich: Layout ungültig"); return; }
    MapgenRegister(LM_EXP_SLOT, l, lm.style, MAPGEN_VARIANTS);
    lmExp = (LmExp *)calloc(1, sizeof *lmExp);
    lmExp->L = l; lmExp->variant = lmVar; lmExp->mode = lmMode;
    LmStamp(lmExp->path, sizeof lmExp->path, "png");
    lmExp->th = SDL_CreateThread(LmExpMain, "export", lmExp);
}
static void LmExpPoll(int wait) {
    if (!lmExp) return;
    if (wait) lmExp->cancel = 1;
    if (!lmExp->done && !wait) return;
    SDL_WaitThread(lmExp->th, NULL);
    if (lmExp->cancel) snprintf(lmMsg, sizeof lmMsg, "Export abgebrochen");
    else if (lmExp->result == 0) snprintf(lmMsg, sizeof lmMsg, "Export gespeichert: %s%s", lmExp->path, ExportHasAlpha(lmExp->mode) ? " (mit Transparenz)" : "");
    else snprintf(lmMsg, sizeof lmMsg, "Export fehlgeschlagen (Fehler %d)", lmExp->result);
    MapgenRegister(LM_EXP_SLOT, NULL, 0, 0);
    MapgenFreeLayout(lmExp->L);
    free(lmExp); lmExp = NULL;
}

/* ---------------- Anzeige ---------------- */

static void LmCompose(void) {
    int mode = lmMode;
    for (int y = 0; y < cvH; y++) {
        unsigned *o = cvOut + (size_t)y * cvW;
        for (int x = 0; x < cvW; x++) {
            size_t i = (size_t)y * LM_MAXC + x;
            unsigned g = cvG[i], q = cvO[i];
            int chk = ((x >> 3) + (y >> 3)) & 1, br = chk ? 84 : 64;
            unsigned r, gg, b;
            if (mode == 2) { int f = cvC[i]; r = (unsigned)(235 - f * 205 / 255); gg = (unsigned)(240 - f * 200 / 255); b = (unsigned)(235 - f * 190 / 255); }
            else {
                int useGround = mode == 0 || mode == 3 || mode == 5, useOverlay = mode == 1 || mode == 3;
                if (useGround) { r = g & 255; gg = (g >> 8) & 255; b = (g >> 16) & 255; } else { r = gg = b = (unsigned)br; }
                if (useOverlay) { unsigned a = q >> 24; r = (r * (255 - a) + (q & 255) * a) / 255; gg = (gg * (255 - a) + ((q >> 8) & 255) * a) / 255; b = (b * (255 - a) + ((q >> 16) & 255) * a) / 255; }
            }
            o[x] = 0xFF000000u | r | (gg << 8) | (b << 16);
        }
    }
    if (!lmTex || lmTexW != cvW || lmTexH != cvH) {
        if (lmTex) DestroyImage(lmTex);
        lmTex = CreateStreamingImage(cvW, cvH); lmTexW = cvW; lmTexH = cvH;
    }
    if (lmTex) UpdateImagePixels(lmTex, cvOut);
    cvDirty = 0;
}

static void LmDrawMarkers(double ix, double iy, double iw, double ih) {
    if (!lmL) return;
    double sx = iw / lm.width, sy = ih / lm.height;
    int nN; const double *nx, *ny; const int *par, *kind; int tour;
    MapgenLayoutTree(lmL, &nN, &nx, &ny, &par, &kind, &tour);
    for (int i = 1; i < nN; i++) {
        int p = par[i];
        DrawLine((int)((ix + nx[i] * sx) * scale), (int)((iy + ny[i] * sy) * scale), (int)((ix + nx[p] * sx) * scale), (int)((iy + ny[p] * sy) * scale), kind[i] ? Col(0x00AADC) : Col(0xF0C800));
    }
    double sxs, sys, dx, dy, len; const double *w; int nw, ns; const MgSpawn *sp;
    MapgenLayoutInfo(lmL, &sxs, &sys, &dx, &dy, &w, &nw, &sp, &ns, &len);
    for (int i = 0; i < ns; i++) {
        int r = sp[i].role; unsigned col = r == SPAWN_BOSS ? 0xFF0000 : r == SPAWN_MINIBOSS ? 0xFF00FF : 0xFF8C00;
        double s = r == SPAWN_BOSS ? 7 : r == SPAWN_MINIBOSS ? 5 : 2.5;
        UiFill(ix + sp[i].x * sx - s / 2, iy + sp[i].y * sy - s / 2, s, s, col);
    }
    for (int i = 0; i < nN; i++) {
        unsigned col = i == 0 ? 0x3CE65A : kind[i] ? 0x00D2FF : 0xFFEB28;
        double s = i == 0 ? 10 : 5;
        UiFill(ix + nx[i] * sx - s / 2 - 1, iy + ny[i] * sy - s / 2 - 1, s + 2, s + 2, 0xFFFFFF);
        UiFill(ix + nx[i] * sx - s / 2, iy + ny[i] * sy - s / 2, s, s, col);
    }
}

static void LmLoadTemplate(int t) {
    const LayoutConf *c = MapgenLayoutConfOf(t);
    if (!c) return;
    lm = *c;
}

static void LmClamp(void) {
    if (lm.style < 0 || lm.style > 2) lm.style = 0;
    if (lm.width < 4096) lm.width = 4096;
    if (lm.height < 2048) lm.height = 2048;
    if (lm.width > MAP_GRID - 512) lm.width = MAP_GRID - 512;
    if (lm.height > MAP_GRID - 512) lm.height = MAP_GRID - 512;
    if (lm.spacing < 512) lm.spacing = 512;
    if (lm.spineNodes < 2) lm.spineNodes = 2;
    if (lm.branchMin < 1) lm.branchMin = 1;
    if (lm.branchMax < lm.branchMin) lm.branchMax = lm.branchMin;
    if (lm.monsters < 0) lm.monsters = 0;
    if (lm.minibosses < 0) lm.minibosses = 0;
    if (lm.secrets < 0) lm.secrets = 0;
    lm.densityMul = cfg.monster_density;
}

void GameLivemap(void) {
    ApplyDisplaySettings(1);
    renderHeight = (int)cfg.render_height; if (renderHeight < 200) renderHeight = 200;
    renderWidth = renderHeight * 16 / 9;
    scale = (double)renderHeight / 1080.0;
    int Canvas = CreateImage(renderWidth, renderHeight);
    if (!Canvas || !UiInitFont()) return;
    int black = FlatTexture(GC(0, 0, 0), 255);
    memset(&lm, 0, sizeof lm);
    strcpy(lm.name, "Livemap"); lm.style = 0; lm.width = 24576; lm.height = 6144; lm.seed = 1; lm.spacing = 768; lm.spineNodes = 60; lm.branches = 20;
    lm.branchMin = 2; lm.branchMax = 6; lm.monsters = 300; lm.minibosses = 3; lm.secrets = 8; lm.densityMul = cfg.monster_density; lm.tourBranches = 1; lm.plazas = 12;
    LmLoadTemplate(0);
    lmPrev = lm; lmPrev.seed++;                       /* erzwingt den ersten Aufbau */
    int prevVar = -1, prevMode = -1;
    snprintf(lmMsg, sizeof lmMsg, "Werte ändern = Vorschau aktualisiert sich. ESC beendet.");
    int quit = 0;
    while (!quit && !ShouldQuit()) {
        int ww = WindowWidth(), wh = WindowHeight();
        double sx = (double)ww / ((double)wh * renderWidth / renderHeight), sy = (double)wh / ((double)ww * renderHeight / renderWidth);
        if (sy < sx) sy = 1; else sx = 1;
        double zw = ww / sx, zh = wh / sy, rx = (ww - zw) / 2, ry = (wh - zh) / 2;
        int mx = GetMouseX(), my = GetMouseY();
        uiMX = mx < 0 ? -1000 : (int)((mx - rx) / zw * 1920); uiMY = my < 0 ? -1000 : (int)((my - ry) / zh * 1080);
        uiClick = GetMousePressed(MOUSEBUTTON_Left) != 0; uiRClick = GetMousePressed(MOUSEBUTTON_Right) != 0;
        uiDown = GetMouseIsPressed(MOUSEBUTTON_Left) != 0; uiWheel = GetMouseWheel();
        uiClickUsed = 0; uiTipItem = NULL;
        int key = GetKey();
        UiFrameInput(&key);
        SetTextInput(uiFocus != 0);
        if (key == 27) quit = 1;

        /* Änderungen erkennen (mit kurzer Verzögerung, damit Tippen/Drehen nicht jedes Mal neu startet) */
        LmClamp();
        { LayoutConf a = lm, b = lmPrev; memset(a.name, 0, sizeof a.name); memset(b.name, 0, sizeof b.name);
          if (memcmp(&a, &b, sizeof a) != 0 || prevVar != lmVar) { lmPrev = lm; prevVar = lmVar; lmPending = 1; lmChangeT = GetTimeSeconds(); } }
        if (lmPending && GetTimeSeconds() - lmChangeT > 0.15 && !uiFocus) LmRebuild();
        if (lmRunning) {
            if (cvNDone < cvNcx * cvNcy) for (int i = 0; i < cvNcx * cvNcy; i++) { int idx = cvOrder[i]; if (!cvDone[idx]) MapgenGetChunk(lmCx0 + idx % cvNcx, lmCy0 + idx / cvNcx, 1); }
            MapgenFrame();
        }
        LmExpPoll(0);
        { static double lastComp = 0; double nowT = GetTimeSeconds(); if ((cvDirty && nowT - lastComp > 0.12) || !lmTex) { LmCompose(); lastComp = nowT; } }

        /* ---- Zeichnen ---- */
        DrawOutput(Canvas);
        UiFill(0, 0, 1920, 1080, 0x1A1618);
        double pw = 1040, ph = 1040, ix = 20, iy = 20, iw = pw, ih = ph;
        if (cvW > 0 && cvH > 0) { if ((double)cvW / cvH > 1) ih = pw * cvH / cvW; else iw = ph * cvW / cvH; ix = 20 + (pw - iw) / 2; iy = 20 + (ph - ih) / 2; }
        if (lmTex) DrawImage(lmTex, (int)(ix * scale), (int)(iy * scale), (int)(iw * scale + 0.999), (int)(ih * scale + 0.999));
        UiFrame(ix - 2, iy - 2, iw + 4, ih + 4, 2, 0x6B5E4D);
        if (lmMode == 4 || lmMode == 5) LmDrawMarkers(ix, iy, iw, ih);

        double X = 1080;
        UiFill(X, 0, 840, 1080, COL_BG);
        UiFill(X, 0, 4, 1080, COL_INK);
        UiText(X + 24, 12, 32, COL_INK, "Livemap  [layout]");
        double y = 62, st = 40, lx = X + 24;
        int ch = 0; (void)ch;
        { int tmax = TemplateCount > 0 ? TemplateCount - 1 : 0; char tn[80]; snprintf(tn, sizeof tn, "%d %s", lmTemplate + 1, TemplateCount > 0 && lmTemplate < TemplateCount ? LayoutNames[lmTemplate] : "-");
          UiSelect(lx, y, 150, 300, "Vorlage", &lmTemplate, 0, tmax, tn);
          if (UiButton(lx + 150 + 38 + 300 + 100, y, 110, 34, "Laden")) { LmLoadTemplate(lmTemplate); } }
        y += st;
        UiTextField(1, lx, y, 250, 340, "name", lm.name, 40); y += st;
        { const char *sn[3] = { "field", "temple", "ruins" }; ch |= UiSelect(lx, y, 250, 220, "style", &lm.style, 0, 2, sn[lm.style]); } y += st;
        ch |= UiNumField(2, lx, y, 250, 220, "width", T_INT, &lm.width, 4096, MAP_GRID - 512, 512); y += st;
        ch |= UiNumField(3, lx, y, 250, 220, "height", T_INT, &lm.height, 2048, MAP_GRID - 512, 512); y += st;
        ch |= UiNumField(4, lx, y, 250, 220, "seed", T_UINT, &lm.seed, 0, 4294967295.0, 1); y += st;
        ch |= UiNumField(5, lx, y, 250, 220, "spacing", T_INT, &lm.spacing, 512, 4096, 64); y += st;
        ch |= UiNumField(6, lx, y, 250, 220, "spine_nodes", T_INT, &lm.spineNodes, 2, 1500, 1); y += st;
        ch |= UiNumField(7, lx, y, 250, 220, "branches", T_INT, &lm.branches, 0, 800, 1); y += st;
        ch |= UiNumField(8, lx, y, 250, 220, "branch_min", T_INT, &lm.branchMin, 1, 40, 1); y += st;
        ch |= UiNumField(9, lx, y, 250, 220, "branch_max", T_INT, &lm.branchMax, 1, 60, 1); y += st;
        ch |= UiNumField(10, lx, y, 250, 220, "monsters", T_INT, &lm.monsters, 0, 3800, 10); y += st;
        ch |= UiNumField(13, lx, y, 250, 220, "minibosses", T_INT, &lm.minibosses, 0, 100, 1); y += st;
        ch |= UiNumField(14, lx, y, 250, 220, "secrets", T_INT, &lm.secrets, 0, 200, 1); y += st;
        ch |= UiCheck(lx, y + 2, "tour_branches", &lm.tourBranches); y += st;
        ch |= UiNumField(11, lx, y, 250, 220, "plazas", T_INT, &lm.plazas, 0, 300, 1); y += st + 14;
        { int v1 = lmVar + 1; UiText(lx, y + 6, 20, COL_INK, "Variation (1-10)");
          if (UiNumField(12, lx, y, 250, 120, "", T_INT, &v1, 1, 10, 1)) {} lmVar = v1 - 1;
          UiText(lx + 250 + 38 + 120 + 90, y + 6, 20, COL_MUTED, LmVariantName(lm.style, lmVar)); }
        y += st + 6;
        { const char *mn[6] = { "Map", "Overlay", "Collision Map", "Map mit Overlay", "Markers", "Map mit Marker" };
          UiSelect(lx, y, 150, 340, "Ansicht", &lmMode, 0, 5, mn[lmMode]); if (lmMode != prevMode) { prevMode = lmMode; cvDirty = 1; } }
        y += st + 6;
        if (UiButtonEx(lx, y, 200, 46, lmExp ? "Export läuft ..." : "export", !lmExp, COL_PARCH_D)) LmExpStart();
        if (UiButton(lx + 230, y, 200, 46, "dump")) LmDump();
        y += 62;
        if (lmExp) { UiBar(lx, y, 780, 24, lmExp->progress / 1000.0, 0x57C257); y += 36; }
        { char b[200]; snprintf(b, sizeof b, "Chunks %d / %d    Knoten %d    Monster %d    Weg %.0f m", cvNDone, cvNcx * cvNcy, lmNodes, lmSpawns, lmPathLen / 100.0);
          UiText(lx, y, 20, COL_INK, b); y += 28;
          snprintf(b, sizeof b, "Leinwand %dx%d (1 Pixel = %d)   Ansicht: %s%s", cvW, cvH, cvD, ExportModeNames[lmMode], ExportHasAlpha(lmMode) ? " (Export mit Transparenz)" : "");
          UiText(lx, y, 18, COL_MUTED, b); y += 26; }
        if (lmErr[0]) { UiText(lx, y, 18, COL_BAD, lmErr); y += 24; }
        UiText(lx, y, 18, COL_INK, lmMsg);
        DrawOutput(Canvas);
        DrawOutput(0);
        DrawImage(black, 0, 0, ww, wh);
        DrawImage(Canvas, (int)floor(rx + 0.5), (int)floor(ry + 0.5), (int)floor(zw + 0.5), (int)floor(zh + 0.5));
        if (getenv("SUPERPANOPTYCUS_SHOT") && getenv("SUPERPANOPTYCUS_SHOT_FILE")) { static int fr = 0; if (++fr == atoi(getenv("SUPERPANOPTYCUS_SHOT")) && lmRunning) SaveScreenshot(getenv("SUPERPANOPTYCUS_SHOT_FILE")); }
        FlipBuffers();
    }
    LmExpPoll(1);
    if (lmRunning) MapgenStop();
}

/* ---------------- --dumpmaps ---------------- */

static void LmSafeName(char *s) { for (; *s; s++) if (strchr("/\\:*?\"<>|", *s)) *s = '_'; }

static void LmDumpProgress(int permille) { printf("\r  %3d %%", permille / 10); fflush(stdout); }

int GameDumpMaps(const char *dir) {
    if (TemplateCount < 1) { fprintf(stderr, "Keine Layouts geladen.\n"); return 1; }
    if (dir && *dir) { char cmd[600]; snprintf(cmd, sizeof cmd, "mkdir -p \"%s\"", dir); if (system(cmd) != 0) { fprintf(stderr, "Ordner %s nicht anlegbar\n", dir); return 1; } }
    int total = TemplateCount * MAPGEN_VARIANTS, n = 0, fails = 0;
    double t0 = GetTimeSeconds();
    ExportProgressCb = LmDumpProgress;
    for (int l = 0; l < TemplateCount; l++) for (int v = 0; v < MAPGEN_VARIANTS; v++) {
        const LayoutConf *c = MapgenLayoutConfOf(l);
        char ln[48], vn[48], file[700];
        snprintf(ln, sizeof ln, "%s", LayoutNames[l]); snprintf(vn, sizeof vn, "%s", LmVariantName(c ? c->style : 0, v));
        LmSafeName(ln); LmSafeName(vn);
        snprintf(file, sizeof file, "%s%s%d_%s - %d_%s.png", dir && *dir ? dir : "", dir && *dir ? "/" : "", l + 1, ln, v + 1, vn);
        n++;
        printf("[%d/%d] %s\n", n, total, file); fflush(stdout);
        volatile int prog = 0;
        int r = ExportMap(l, v, EXP_MAPOVL, file, 0, &prog, NULL);
        printf("\r  100 %%\n");
        if (r) { fails++; fprintf(stderr, "  Fehler %d bei %s\n", r, file); }
    }
    printf("Fertig: %d Bilder, %d Fehler, %.0f s\n", total - fails, fails, GetTimeSeconds() - t0);
    return fails ? 1 : 0;
}
#else
void GameLivemap(void) {}
static void LmDumpProgress(int permille) { printf("\r  %3d %%", permille / 10); fflush(stdout); }

int GameDumpMaps(const char *dir) { (void)dir; return 1; }
#endif
