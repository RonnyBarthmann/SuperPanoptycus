/* God-View: freie Kamera über den gesamten Adressraum (alle Karten). Sie folgt keinem Helden.
 * Mausrad = Zoom (um den Mauszeiger), Ziehen = Verschieben, Klick auf einen Helden = dessen Vollbild.
 * Zoom: unbegrenzt (nur ein Rechenschutz bei 1e-6 .. 1e6); "0" zeigt den ganzen Adressraum (alle Layouts x alle Varianten).
 * (wird von game.c nach screens.c eingebunden)
 *
 * Wie gezeichnet wird:
 *  - Die Karte (Layout L, Variante V) liegt in der Welt bei (L * MAP_GRID, V * MAP_GRID); der Adressraum ist also
 *    TemplateCount * MAP_GRID breit und MAPGEN_VARIANTS * MAP_GRID hoch. Der größte Teil davon ist leer.
 *  - Weit herausgezoomt gibt es nur eine Übersicht: Kartenrahmen, Ausdehnung und Wegenetz der belegten Karten,
 *    Helden als Markierungen, Boss-Monster als Punkte.
 *  - Ab GOD_CHUNKS werden die schon erzeugten Kartenstücke dazugezeichnet (sie werden aber erst ab etwa GOD_REQUEST
 *    angefordert, damit nicht Tausende auf einmal erzeugt werden).
 *  - Ab GOD_DETAIL kommen die echten Figuren dazu (Monster, Helden, Geschosse, Effekte): dieselben Zeichenfunktionen
 *    wie in der Heldenansicht, nur mit anderer Abbildung (gVX/gVY/gVW/gVH und "scale", siehe maps.c). */

#define GOD_ZLO      1e-6     /* nur Schutz vor Rechenfehlern: praktisch unbegrenzt heraus-/hineinzoomen */
#define GOD_ZHI      1e6
#define GOD_DETAIL   0.2      /* ab hier echte Figuren, darunter Markierungen */
#define GOD_CHUNKS   0.0      /* Kartenstücke bei jedem Zoom; DrawMapLayer lässt sie weg, sobald mehr als 40000 sichtbar wären (bei 512er-Stücken unter Zoom ~0.014) */
#define GOD_REQUEST  1500     /* so viele Kartenstücke darf die Ansicht höchstens je Bild anfordern (die der Bildmitte nächsten); gezeichnet werden alle schon vorhandenen */
#define GOD_CX       960.0    /* Bildmitte des freien Bereichs unter der Kopfzeile */
#define GOD_CY       579.0

static double godX, godY, godZ = 0;       /* Kamera: Weltpunkt in der Bildmitte, Zoom */
static int    godInit = 0, godFocus = 0;
static int    godDown = 0, godMoved = 0;  /* Ziehen mit der Maus */
static double godLastX, godLastY, godPressX, godPressY;

static double GodWorldW(void) { return (double)TemplateCount * MAP_GRID; }
static double GodWorldH(void) { return (double)MAPGEN_VARIANTS * MAP_GRID; }
static double GodZMin(void) {
    double zw = 1920.0 / (GodWorldW() * 1.04), zh = 1000.0 / (GodWorldH() * 1.04);
    return zw < zh ? zw : zh;
}
static double GodSX(double wx) { return GOD_CX + (wx - godX) * godZ; }
static double GodSY(double wy) { return GOD_CY + (wy - godY) * godZ; }

static void GodClamp(void) {
    if (godZ < GOD_ZLO) godZ = GOD_ZLO;
    if (godZ > GOD_ZHI) godZ = GOD_ZHI;
    if (godX < 0) godX = 0;
    if (godX > GodWorldW()) godX = GodWorldW();
    if (godY < 0) godY = 0;
    if (godY > GodWorldH()) godY = GodWorldH();
}
static void GodFit(void) { godX = GodWorldW() / 2; godY = GodWorldH() / 2; godZ = GodZMin(); GodClamp(); }

/* Zoom um den Bildpunkt (mx, my): der Weltpunkt darunter bleibt dort */
static void GodZoomAt(double mx, double my, double factor) {
    double wx = godX + (mx - GOD_CX) / godZ, wy = godY + (my - GOD_CY) / godZ;
    godZ *= factor;
    if (godZ < GOD_ZLO) godZ = GOD_ZLO;
    if (godZ > GOD_ZHI) godZ = GOD_ZHI;
    godX = wx - (mx - GOD_CX) / godZ; godY = wy - (my - GOD_CY) / godZ;
    GodClamp();
}

static int GodHeroOnMap(int h) { return heroes[h].isHero && heroes[h].inst >= 0 && heroes[h].stage >= 0; }

static void GodCenterOnHero(int h) { godX = heroes[h].x; godY = heroes[h].y; GodClamp(); }

static void GodNextHero(void) {
    for (int i = 1; i <= MAX_HEROES; i++) {
        int k = (godFocus + i) % MAX_HEROES;
        if (GodHeroOnMap(k)) { godFocus = k; GodCenterOnHero(k); return; }
    }
}

/* erster Aufruf: beim aktiven Helden beginnen, sonst Gesamtübersicht */
static void GodEnsureInit(void) {
    if (godInit && godZ > 0) return;
    godInit = 1; godFocus = activeHero;
    if (activeHero >= 0 && activeHero < MAX_HEROES && GodHeroOnMap(activeHero)) { godZ = 0.35; GodCenterOnHero(activeHero); }
    else GodFit();
    GodClamp();
}

/* Tasten (aus HandleKey): + - zoomen, 0 = alles zeigen, h = nächster Held */
static void GodKey(int key) {
    GodEnsureInit();
    if (key == '+' || key == '=') GodZoomAt(GOD_CX, GOD_CY, 1.25);
    else if (key == '-') GodZoomAt(GOD_CX, GOD_CY, 0.8);
    else if (key == '0') GodFit();
    else if (key == 'h') GodNextHero();
}

/* ---- Zeichen-Helfer (logische Koordinaten, an den Bildrand gekürzt) ---- */

static void GodFillRect(double x0, double y0, double x1, double y1, int col) {
    if (x1 < 0 || y1 < 0 || x0 > 1920 || y0 > 1080) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 1920) x1 = 1920;
    if (y1 > 1080) y1 = 1080;
    if (x1 <= x0 || y1 <= y0) return;
    UiFillC(x0, y0, x1 - x0, y1 - y0, col);
}
static void GodFrameRect(double x0, double y0, double x1, double y1, int col) {
    double t = 1.0 / scale;                                   /* ein Pixel */
    GodFillRect(x0, y0, x1, y0 + t, col);
    GodFillRect(x0, y1 - t, x1, y1, col);
    GodFillRect(x0, y0, x0 + t, y1, col);
    GodFillRect(x1 - t, y0, x1, y1, col);
}
static void GodLine(double wx1, double wy1, double wx2, double wy2, int col) {
    double ax = GodSX(wx1), ay = GodSY(wy1), bx = GodSX(wx2), by = GodSY(wy2);
    if ((ax < -20 && bx < -20) || (ax > 1940 && bx > 1940) || (ay < -20 && by < -20) || (ay > 1100 && by > 1100)) return;
    DrawLine((int)(ax * scale), (int)(ay * scale), (int)(bx * scale), (int)(by * scale), col);
}

/* Übergang zur Weltabbildung der Heldenansicht-Funktionen und zurück */
static double godScale0;
static void GodWorldBegin(void) {
    godScale0 = scale; scale = godScale0 * godZ;
    gVX = GOD_CX / godZ; gVY = GOD_CY / godZ; gVW = 1920.0 / godZ; gVH = 1080.0 / godZ;
}
static void GodWorldEnd(void) {
    scale = godScale0;
    gVX = 960; gVY = 540; gVW = 1920; gVH = 1080;
}

static void GodShadowText(double x, double y, double size, unsigned rgb, const char *s) {
    UiText(x + 1, y + 1, size, 0x000000, s);
    UiText(x, y, size, rgb, s);
}

/* ---- Karten: Rahmen, Ausdehnung, Wegenetz ---- */

static void GodDrawMaps(void) {
    double pitch = MAP_GRID * godZ;                           /* Kantenlänge einer Kartenzelle auf dem Bildschirm */
    int usedTile[MAPGEN_MAX_LAYOUTS][MAPGEN_VARIANTS], stageOf[MAPGEN_MAX_LAYOUTS][MAPGEN_VARIANTS];
    memset(usedTile, 0, sizeof usedTile);
    for (int s = 0; s < StageCount; s++) {
        int t = Stages[s].tmpl, v = Stages[s].variant;
        if (t >= 0 && t < TemplateCount && t < MAPGEN_MAX_LAYOUTS && v >= 0 && v < MAPGEN_VARIANTS) { usedTile[t][v] = 1; stageOf[t][v] = s; }
    }
    /* Raster der Kartenzellen */
    if (pitch >= 8) {
        int fc = ColA(0x8A7A60, 110);
        for (int t = 0; t < TemplateCount; t++) for (int v = 0; v < MAPGEN_VARIANTS; v++)
            GodFrameRect(GodSX((double)t * MAP_GRID), GodSY((double)v * MAP_GRID), GodSX((double)(t + 1) * MAP_GRID), GodSY((double)(v + 1) * MAP_GRID), fc);
    }
    for (int t = 0; t < TemplateCount; t++) for (int v = 0; v < MAPGEN_VARIANTS; v++) {
        if (t >= MAPGEN_MAX_LAYOUTS || !usedTile[t][v]) continue;
        double ox = (double)t * MAP_GRID, oy = (double)v * MAP_GRID;
        const LayoutConf *lc = MapgenLayoutConfOf(t);
        double w = lc ? lc->width : 20000, h = lc ? lc->height : 20000;
        double x0 = GodSX(ox), y0 = GodSY(oy), x1 = GodSX(ox + w), y1 = GodSY(oy + h);
        if (x1 < 0 || x0 > 1920 || y1 < 0 || y0 > 1080) continue;
        const StageDef *S = &Stages[stageOf[t][v]];
        /* Ausdehnung der Karte */
        GodFillRect(x0, y0, x1, y1, ColA(S->kind == STAGE_STORY ? 0x3E7A52 : S->kind == STAGE_TEMPLE ? 0x7A6A3E : 0x6A3E7A, 90));
        GodFrameRect(x0, y0, x1, y1, ColA(0xE8D8A8, 200));
        /* Wegenetz (weit heraus nur jeder n-te Abschnitt) */
        const Template *T = &Templates[t];
        if (T->nNode > 1) {
            double avg = T->pathLen / T->nNode * godZ;        /* mittlere Abschnittslänge in Bildpixeln */
            int stride = avg >= 1.5 ? 1 : (int)(1.5 / (avg > 0.05 ? avg : 0.05));
            if (stride > 16) stride = 16;
            int cm = ColA(0xF2E2A0, 210), cb = ColA(0xC8B070, 150);
            for (int i = 1; i < T->nNode; i += stride) {
                int p = T->par[i];
                GodLine(ox + T->nodeX[p], oy + T->nodeY[p], ox + T->nodeX[i], oy + T->nodeY[i], T->kind[i] == 0 ? cm : cb);
            }
        }
        /* Beschriftung in der sichtbaren linken oberen Ecke der Karte */
        if (x1 - x0 >= 26) {
            char lab[96]; snprintf(lab, sizeof lab, "%s", S->name);
            double lx = x0 + 3, ly = y0 + 2;
            if (lx < 6) lx = 6;
            if (ly < 84) ly = 84;
            if (lx < x1 - 40 && ly < y1 - 14) GodShadowText(lx, ly, 15, 0xFFFFFF, lab);
        }
    }
    /* Kartenzellen-Nummern am Rand, wenn die Zellen groß genug sind */
    if (pitch >= 60) {
        char b[16];
        for (int t = 0; t < TemplateCount; t++) { double sx = GodSX((double)t * MAP_GRID) + pitch / 2; if (sx > 0 && sx < 1920) { snprintf(b, sizeof b, "L%d", t); GodShadowText(sx - 10, 84, 16, 0xFFE9CC, b); } }
        for (int v = 0; v < MAPGEN_VARIANTS; v++) { double sy = GodSY((double)v * MAP_GRID) + pitch / 2; if (sy > 90 && sy < 1080) { snprintf(b, sizeof b, "V%d", v); GodShadowText(6, sy - 9, 16, 0xFFE9CC, b); } }
    }
}

/* ---- Figuren ---- */

static void GodDrawEntitiesFar(void) {          /* Markierungen statt Figuren */
    /* Monster: Bosse und Zwischenbosse immer, normale erst bei etwas mehr Zoom */
    for (int in = 0; in < MAX_HEROES; in++) {
        const Instance *I = &instances[in];
        if (!I->used) continue;
        for (int i = 0; i < I->nMon; i++) {
            const Monster *m = &I->mon[i];
            if (!m->alive) continue;
            if (m->role == ROLE_NORMAL && godZ < 0.02) continue;
            double sx = GodSX(m->x), sy = GodSY(m->y);
            if (sx < -10 || sx > 1930 || sy < 70 || sy > 1090) continue;
            if (m->role == ROLE_BOSS) { UiFill(sx - 5, sy - 5, 10, 10, 0x000000); UiFill(sx - 4, sy - 4, 8, 8, 0xFF3030); }
            else if (m->role == ROLE_MINIBOSS) { UiFill(sx - 3, sy - 3, 6, 6, 0xFF9A30); }
            else UiFill(sx - 1, sy - 1, godZ >= 0.1 ? 3 : 2, godZ >= 0.1 ? 3 : 2, TierColor(m->tier));
        }
    }
}

static void GodDrawEntitiesNear(void) {         /* echte Figuren */
    GodWorldBegin();
    for (int in = 0; in < MAX_HEROES; in++) {
        if (!instances[in].used) continue;
        DrawChests(in, godX, godY);
        for (int i = 0; i < instances[in].nMon; i++) DrawMonster(in, i, godX, godY);
        DrawProjectiles(in, godX, godY);
        DrawEffects(in, godX, godY);
    }
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!GodHeroOnMap(h)) continue;
        double sx = gVX + heroes[h].x - godX, sy = gVY + heroes[h].y - godY;
        if (sx < -150 || sx > gVW + 150 || sy < -150 || sy > gVH + 150) continue;
        DrawHeroFigureAt(h, sx, sy);
    }
    DrawOverlay(godX, godY);
    for (int in = 0; in < MAX_HEROES; in++) if (instances[in].used) DrawFloatTexts(in, godX, godY);
    GodWorldEnd();
}

static void GodDrawHeroLabels(void) {
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!GodHeroOnMap(h)) continue;
        const Hero *H = &heroes[h];
        double sx = GodSX(H->x), sy = GodSY(H->y);
        if (sx < -100 || sx > 2020 || sy < 60 || sy > 1140) continue;
        int dead = H->hp <= 0;
        if (godZ < GOD_DETAIL) {
            UiFill(sx - 8, sy - 8, 16, 16, 0x101010);
            UiFill(sx - 6, sy - 6, 12, 12, dead ? 0x777777 : CLASS_COLORS[H->class % CLASS_COUNT]);
            if (h == activeHero) UiFrame(sx - 11, sy - 11, 22, 22, 2, 0xFFFFFF);
            GodShadowText(sx + 12, sy - 9, 16, 0xFFFFFF, H->name);
        } else {
            double top = sy - 90 * godZ - 14;
            double w = 120;
            UiBar(sx - w / 2, top, w, 10, H->hpMax > 0 ? H->hp / H->hpMax : 0, 0xD04040);
            UiTextC(sx, top - 22, 18, 0xFFFFFF, H->name);
            if (h == activeHero) UiFrame(sx - 40 * godZ - 6, sy - 40 * godZ - 6, 80 * godZ + 12, 80 * godZ + 12, 2, 0xFFFFFF);
        }
    }
}

/* Held unter dem Mauszeiger (-1 = keiner) */
static int GodHeroAt(double mx, double my) {
    int best = -1; double bd = 1e9;
    double rad = godZ >= GOD_DETAIL ? 50 * godZ + 8 : 14;
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!GodHeroOnMap(h)) continue;
        double d = Dist(mx, my, GodSX(heroes[h].x), GodSY(heroes[h].y));
        if (d < rad && d < bd) { bd = d; best = h; }
    }
    return best;
}

/* ---- Hauptfunktion ---- */

static void GodViewScreen(void) {
    GodEnsureInit();
    /* Bereiche, in denen Maus-Eingaben nicht die Karte bewegen */
    int onUi = UiHover(16, 86, 700, 56) || UiHover(16, 975, 560, 96) || uiBlock;

    /* Zoom und Verschieben (vor dem Zeichnen, damit das Bild gleich stimmt) */
    if (uiWheel && !onUi && uiMY > 78) {
        int n = uiWheel > 5 ? 5 : uiWheel < -5 ? -5 : uiWheel;
        GodZoomAt(uiMX, uiMY, pow(1.25, n));
        uiWheel = 0;
    }
    int clickHero = -1;
    if (uiClick && !uiClickUsed && !onUi && uiMY > 78) { godDown = 1; godMoved = 0; godLastX = godPressX = uiMX; godLastY = godPressY = uiMY; }
    if (godDown) {
        if (uiDown) {
            if (Dist(uiMX, uiMY, godPressX, godPressY) > 6) godMoved = 1;
            if (godMoved) { godX -= (uiMX - godLastX) / godZ; godY -= (uiMY - godLastY) / godZ; GodClamp(); }
            godLastX = uiMX; godLastY = uiMY;
        } else {
            godDown = 0;
            if (!godMoved) clickHero = GodHeroAt(godPressX, godPressY);
        }
    }

    /* Zeichnen */
    UiFill(0, 0, 1920, 1080, 0x0E0C10);
    GodDrawMaps();
    if (godZ >= GOD_CHUNKS) {   /* GOD_CHUNKS = 0: immer; DrawMapLayer bricht selbst ab, wenn zu viele Stücke sichtbar wären */
        GodWorldBegin();
        gMapKeepBG = 1; gMapReqMax = GOD_REQUEST;
        DrawMapLayer(godX, godY, 0);
        gMapKeepBG = 0; gMapReqMax = 1L << 30;
        GodWorldEnd();
    }
    if (godZ >= GOD_DETAIL) GodDrawEntitiesNear(); else GodDrawEntitiesFar();
    GodDrawHeroLabels();

    /* Werkzeugleiste */
    UiFillA(10, 84, 716, 64, 0x2B2118, 200);
    if (UiButton(16, 90, 170, 52, "Alles zeigen")) GodFit();
    if (UiButton(194, 90, 130, 52, "Zoom 1x")) GodZoomAt(GOD_CX, GOD_CY, 1.0 / godZ);
    if (UiButtonEx(332, 90, 160, 52, "Nächster Held", 1, COL_PARCH_D)) GodNextHero();
    UiTextf(504, 92, 20, 0xFFE9CC, "Zoom %.3gx", godZ);
    UiText(504, 116, 15, 0xFFC89A, "Mausrad = Zoom, Ziehen = verschieben");

    /* Infofeld unten links: Weltposition und Karte unter dem Mauszeiger */
    int hov = !onUi && uiMY > 78 && uiMX >= 0 && uiMX <= 1920 && uiMY <= 1080;
    int hh = hov ? GodHeroAt(uiMX, uiMY) : -1;
    UiFillA(10, 975, 566, 96, 0x2B2118, 200);
    if (hov) {
        double wx = godX + (uiMX - GOD_CX) / godZ, wy = godY + (uiMY - GOD_CY) / godZ;
        int L = (int)floor(wx / MAP_GRID), V = (int)floor(wy / MAP_GRID);
        UiTextf(20, 981, 18, 0xFFE9CC, "Welt %.0f / %.0f", wx, wy);
        if (L >= 0 && L < TemplateCount && V >= 0 && V < MAPGEN_VARIANTS) {
            int found = -1;
            for (int s = 0; s < StageCount; s++) if (Stages[s].tmpl == L && Stages[s].variant == V) { found = s; break; }
            UiTextf(20, 1005, 18, 0xFFE9CC, "Layout %d, Variante %d: %s", L, V, found >= 0 ? Stages[found].name : "(von keiner Karte belegt)");
        } else UiText(20, 1005, 18, 0xFFC89A, "außerhalb des Adressraums");
        if (hh >= 0) UiTextf(20, 1033, 18, 0xFFFFFF, "%s Lv %d - Klick = Vollbild", heroes[hh].name, heroes[hh].level);
    } else UiText(20, 981, 18, 0xFFC89A, "Mauszeiger über die Karte bewegen");

    if (clickHero >= 0) { activeHero = clickHero; godFocus = clickHero; screen = SCR_HERO; }
}
