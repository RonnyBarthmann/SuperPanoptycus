/* Bildschirme: Vollbild-Held, 2x2-Raster, Menü (Helden, Inventar, Herstellen, Shop, Karten).
 * (wird von game.c eingebunden) */

enum { SCR_HERO = 0, SCR_GRID, SCR_MENU, SCR_GOD };
enum { TAB_HEROES = 0, TAB_INV, TAB_CRAFT, TAB_SHOP, TAB_MAPS, TAB_OFFLINE, TAB_SETTINGS, TAB_COUNT };

/* Scroll-Zustände der Listen */
static UiScroll scEquipPick, scHeroes, scChests, scCraft, scChapters, scStages, scMapHeroes, scSettings;
static char newHeroName[20];

static int  screen = SCR_GRID;
static int  menuTab = TAB_HEROES;
static int  activeHero = 0;
static int  selHero = 0;                 /* im Menü gewählter Held */
static int  selInv = -1;                 /* gewähltes Inventar-Item */
static int  selSlot = -1;                /* gewählter Ausrüstungs-Slot (Helden-Tab) */
static void UiTextWrapped(double x, double y, double w, double size, unsigned int rgb, const char *s);
static int  craftQty = 1;                /* Herstellen: gewünschte Anzahl */
static int  upOpen = 0;                  /* Verstärkungs-Overlay: 0 zu, 1 Ausrüstungs-Slot (selHero/selSlot), 2 Inventar (selInv) */
static int  upLast = 0;                  /* Ergebnis des letzten Versuchs: 0 keins, 1 Erfolg, 2 Fehlschlag */
static int  pickClass = 0;               /* Klassenwahl-Dialog offen */
static int  confirmDismiss = 0;
static int  craftCat = 0, craftClass = 0, craftSel = -1;
static int  mapGroup = 0, mapSel = -1, mapHeroA = -1, mapHeroB = -1;
static char toast[120]; static int toastTimer = 0;

static void GodViewScreen(void);          /* godview.c */
static void GodKey(int key);

static const char *NAV_NAMES[TAB_COUNT] = { "Helden", "Inventar", "Herstellen", "Shop", "Karten", "Offline", "Einstellungen" };

#define Toast(...) do { snprintf(toast, sizeof toast, __VA_ARGS__); toastTimer = 200; } while (0)

static const char *EQ_NAMES[EQ_COUNT] = {
    "Waffe", "Sekundär", "Helm", "Brust", "Handschuhe", "Stiefel", "Beutel",
    "Halskette", "Ring", "Ring", "Trank 1", "Trank 2", "Trank 3", "Flügel"
};

static int NextHeroAfter(int h, int dir) {
    for (int i = 1; i <= MAX_HEROES; i++) {
        int k = ((h + dir * i) % MAX_HEROES + MAX_HEROES) % MAX_HEROES;
        if (heroes[k].isHero) return k;
    }
    return h;
}

static int FirstHero(void) { for (int i = 0; i < MAX_HEROES; i++) if (heroes[i].isHero) return i; return -1; }

static int CollectAllChests(void) {
    int total = 0, items = 0; gAutoDisCount = 0;
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!heroes[h].isHero) continue;
        int it = 0; total += CollectChests(h, &it); items += it;
    }
    if (total > 0 && gAutoDisCount) Toast("%d Kisten geöffnet (%d Ausrüstungsteile, %d automatisch zerlegt)", total, items, gAutoDisCount);
    else if (total > 0) Toast("%d Kisten geöffnet (%d Ausrüstungsteile)", total, items);
    else Toast("Keine Kisten zum Einsammeln");
    return total;
}

/* ================================================================== */
/* Navigation / Kopfzeile                                             */
/* ================================================================== */

static void DrawNavBar(int showTabs) {
    UiFill(0, 0, 1920, 78, 0x2B2118);
    double x = 16;
    int dbg = DebugMode();   /* God-View-Reiter und engeres Layout nur mit --debug */
    if (UiButtonEx(x, 10, dbg ? 130 : 150, 56, "Raster", 1, screen == SCR_GRID ? 0xFFE9CC : COL_PARCH_D)) screen = SCR_GRID;
    x += dbg ? 140 : 166;
    if (UiButtonEx(x, 10, dbg ? 130 : 150, 56, "Vollbild", FirstHero() >= 0, screen == SCR_HERO ? 0xFFE9CC : COL_PARCH_D)) { if (!heroes[activeHero].isHero) activeHero = FirstHero(); screen = SCR_HERO; }
    x += dbg ? 140 : 182;
    if (dbg) {
        if (UiButtonEx(x, 10, 130, 56, "God-View", 1, screen == SCR_GOD ? 0xFFE9CC : COL_PARCH_D)) screen = SCR_GOD;
        x += 156;
    }
    for (int t = 0; t < TAB_COUNT; t++) {
        double tw = t == TAB_SETTINGS ? (dbg ? 160 : 176) : (dbg ? 124 : 140);
        if (UiButtonEx(x, 10, tw, 56, NAV_NAMES[t], 1, (screen == SCR_MENU && menuTab == t) ? 0xFFE9CC : COL_PARCH_D)) { screen = SCR_MENU; menuTab = t; }
        x += tw + 8;
    }
    (void)showTabs;
    char a[32]; FormatNumber(player.gold, a, sizeof a);
    UiTextf(1500, 6, 28, 0xFFD34D, "Gold %s", a);
    UiTextf(1500, 38, 24, 0xFFE9CC, "Spieler Lv %d   Helden %d/%d", player.level, HeroCount(), HeroSlots());
    UiBar(1700, 12, 200, 12, player.level >= PLAYER_MAX_LEVEL ? 1 : player.xp / PlayerXpNeeded(player.level), 0xD9A400);
}

static void DrawToast(void) {
    if (toastTimer <= 0) return;
    toastTimer--;
    double w = UiTextWidth(toast, 28) + 40;
    UiFill(960 - w / 2 - 3, 990 - 3, w + 6, 52 + 6, COL_INK);
    UiFill(960 - w / 2, 990, w, 52, COL_PARCH_L);
    UiTextC(960, 998, 28, COL_INK, toast);
}

/* ================================================================== */
/* Vollbild-Held: Eingabe                                             */
/* ================================================================== */

static int HudZone(double x, double y) {
    HudLayout L = HudGet(1.0);
    if (x < 410 && y < 190) return 1;
    if (x > 1500 && y < 110) return 1;
    if (y > L.stripY - 4) return 1;
    if (y > L.skillY && x > L.skillX && x < 1910) return 1;
    return 0;
}

static void HeroScreenInput(int h) {
    Hero *H = &heroes[h];
    HudLayout L = HudGet(1.0);
    { int w = HeroDeathWait(h); if (w >= 0) {
        UiTextf(760, 560, 32, 0xFFE9CC, "Gefallen - Neustart in %d:%02d", w / 60, w % 60);
        if (UiButton(760, 610, 400, 60, "Wartezeit überspringen")) HeroSkipDeath(h);
    } }
    double sz = 80;
    if (uiClick && UiHover(1900 - sz, 20, sz, sz))      { H->autopilotEnabled = !H->autopilotEnabled; H->manualTimer = 0; H->xTarget = H->x; H->yTarget = H->y; uiClickUsed = 1; }
    else if (uiClick && UiHover(1900 - 2 * sz - 20, 20, sz, sz)) { screen = SCR_GRID; uiClickUsed = 1; }
    else if (uiClick && UiHover(1900 - 3 * sz - 40, 20, sz, sz)) { screen = SCR_MENU; uiClickUsed = 1; }
    else if (uiClick && uiMY > L.stripY - 4) {
        double bsz = L.stripH - 6; int tog = -1;
        for (int t = 0; t < TIER_COUNT; t++) if (UiHover(20 + t * (bsz + 14), L.stripY + 3, bsz, bsz)) tog = t;
        if (tog >= 0) { H->chestMask ^= 1u << tog; uiClickUsed = 1; }
        else { int n = 0; CollectChests(h, &n); Toast("Kisten von %s eingesammelt", H->name); uiClickUsed = 1; }
    }
    else if (uiClick) {
        for (int s = 0; s < 4; s++) if (UiHover(L.skillX + s * (L.size + L.gap), L.skillY, L.size, L.size)) { HeroUseSkill(h, s); uiClickUsed = 1; }
        for (int s = 0; s < 3; s++) if (UiHover(L.potX + s * (L.size + L.gap), L.potY, L.size, L.size)) { HeroUsePotion(h, s); uiClickUsed = 1; }
    }
    /* Kurz nach dem Öffnen der Ansicht (der Klick dazu zählt sonst als Klick in die Karte) keine Karten-Klicks.
     * Wird die Funktion länger nicht aufgerufen (andere Ansicht), beginnt beim nächsten Aufruf ein neuer Cooldown. */
    {
        static double lastCall = -1, blockUntil = 0;
        double now = GetTimeSeconds();
        if (lastCall < 0 || now - lastCall > 0.25) blockUntil = now + cfg.view_click_cooldown_ms / 1000.0;
        lastCall = now;
        if (now < blockUntil) return;
    }
    if (uiClickUsed || H->stage < 0 || H->inst < 0 || H->hp <= 0) return;
    if (HudZone(uiMX, uiMY)) return;

    double wx = H->x + (uiMX - 960), wy = H->y + (uiMY - 540);
    Instance *I = &instances[H->inst];
    if (uiClick || uiDown) {
        int mon = -1;
        if (uiClick) for (int i = 0; i < I->nMon; i++)
            if (I->mon[i].alive && Dist(wx, wy, I->mon[i].x, I->mon[i].y) < I->mon[i].radius + 14) { mon = i; break; }
        if (mon >= 0) { H->focus = mon; H->manualTimer = 240; }
        else if (uiDown) { H->focus = -1; H->xTarget = wx; H->yTarget = wy; H->manualTimer = 120; }   /* Maus halten = dauerhaft laufen */
    }
    if (uiRClick && !H->attacking) { H->manualTimer = 60; HeroBasicAttack(h, LookAt(H->x, H->y, wx, wy), -1); }
    if (!H->autopilotEnabled || H->manualTimer > 0)
        if (!H->attacking && !H->skilling && H->focus < 0 && !H->walking) H->angle = LookAt(H->x, H->y, wx, wy);
}

/* ================================================================== */
/* Raster-Ansicht (2x2)                                               */
/* ================================================================== */

static const double CELL_X[4] = { 238, 970, 238, 970 };
static const double CELL_Y[4] = { 130, 130, 550, 550 };
#define CELL_W 712
#define CELL_H 400

static int swapCell = -1;     /* Feld, für das gerade ein Held gewählt wird */

/* ---- 4x4-Anordnung: alle 16 Plätze fest (Platz n = Held n) ---- */
#define CELL4_X0 192.0
#define CELL4_Y0 92.0
#define CELL4_W  376.0
#define CELL4_H  211.5
#define CELL4_GAP 8.0
static int gMini[MAX_HEROES];            /* kleine Zeichenflächen der 4x4-Kacheln (in game.c erzeugt) */
static int gMiniW, gMiniH;

/* Held h in die kleine Zeichenfläche idx zeichnen: "scale" und Größe werden dafür kurz auf die kleine Fläche umgestellt */
static void DrawHeroMini(int idx, int h) {
    int sw = renderWidth, sh = renderHeight; double ss = scale;
    if (!gMini[idx]) {   /* Zeichenfläche erst bei Bedarf anlegen (nur --debug) */
        gMiniW = (int)(CELL4_W * scale + 0.5); gMiniH = (int)(CELL4_H * scale + 0.5);
        if (gMiniW < 16) gMiniW = 16;
        if (gMiniH < 9) gMiniH = 9;
        gMini[idx] = CreateImage(gMiniW, gMiniH);
        if (!gMini[idx]) return;
    }
    renderWidth = gMiniW; renderHeight = gMiniH; scale = gMiniW / 1920.0;
    DrawHeroView(gMini[idx], h, 0);
    renderWidth = sw; renderHeight = sh; scale = ss;
}

static void Grid4Screen(int canvas) {
    for (int i = 0; i < MAX_HEROES; i++) {
        double x = CELL4_X0 + (i % 4) * (CELL4_W + CELL4_GAP), y = CELL4_Y0 + (i / 4) * (CELL4_H + CELL4_GAP);
        int on = heroes[i].isHero;
        if (on) DrawHeroMini(i, i);
        DrawOutput(canvas);
        if (on) DrawImageScaled(gMini[i], x, y, CELL4_W, CELL4_H);
        else DrawImageScaled(HeroBG, x, y, CELL4_W, CELL4_H);
        UiFrame(x - 2, y - 2, CELL4_W + 4, CELL4_H + 4, 2, COL_INK);
    }
    for (int i = 0; i < MAX_HEROES; i++) {
        double x = CELL4_X0 + (i % 4) * (CELL4_W + CELL4_GAP), y = CELL4_Y0 + (i / 4) * (CELL4_H + CELL4_GAP);
        Hero *H = &heroes[i];
        char t[96];
        if (!H->isHero) {
            UiTextC(x + CELL4_W / 2, y + CELL4_H / 2 - 22, 26, 0xFFE9CC, "Leer");
            snprintf(t, sizeof t, "Platz %d", i + 1);
            UiTextC(x + CELL4_W / 2, y + CELL4_H / 2 + 8, 20, 0xFFC89A, t);
            continue;
        }
        /* Kopfzeile: Platz, Name, Level, Karte */
        UiFillA(x, y, CELL4_W, 28, 0x2B2118, 175);
        UiFill(x, y, 6, 28, CLASS_COLORS[H->class % CLASS_COUNT]);
        snprintf(t, sizeof t, "%d  %s  Lv %d", i + 1, H->name, H->level);
        UiText(x + 12, y + 4, 18, 0xFFE9CC, t);
        if (H->inst >= 0) { const char *sn = Stages[instances[H->inst].stage].name; UiTextR(x + CELL4_W - 6, y + 7, 14, 0xFFC89A, sn); }
        else UiTextR(x + CELL4_W - 6, y + 7, 14, 0xFFC89A, "im Lager");
        /* Leben / Mana / Kisten unten */
        UiFillA(x, y + CELL4_H - 26, CELL4_W, 26, 0x2B2118, 175);
        UiBar(x + 8, y + CELL4_H - 21, 150, 10, H->hpMax > 0 ? H->hp / H->hpMax : 0, 0xD04040);
        UiBar(x + 8, y + CELL4_H - 9, 150, 5, H->manaMax > 0 ? H->mana / H->manaMax : 0, 0x3A6FE0);
        int tot = HeroChestTotal(i);
        snprintf(t, sizeof t, "Kisten %d/%d", tot, H->capacity);
        UiTextR(x + CELL4_W - 8, y + CELL4_H - 22, 16, tot >= H->capacity ? 0xFF7070 : 0xFFE9CC, t);
        if (UiButtonEx(x + CELL4_W - 112, y + 34, 106, 26, "Einsammeln", tot > 0, tot > 0 ? 0xFFD34D : COL_PARCH_D)) { int n; CollectChests(i, &n); Toast("%s: Kisten eingesammelt", H->name); }
        int w = HeroDeathWait(i);
        if (w >= 0) {
            snprintf(t, sizeof t, "Gefallen - Neustart in %d:%02d", w / 60, w % 60);
            UiTextC(x + CELL4_W / 2, y + CELL4_H / 2 - 24, 20, 0xFFE9CC, t);
            if (UiButtonEx(x + CELL4_W / 2 - 80, y + CELL4_H / 2 + 6, 160, 30, "Überspringen", 1, 0xE8B0A8)) HeroSkipDeath(i);
        }
        if (UiHover(x, y, CELL4_W, CELL4_H) && uiClick && !uiClickUsed) { activeHero = i; screen = SCR_HERO; uiClickUsed = 1; }
    }
}

/* Reiter unter dem Raster: vier 2x2-Anordnungen und die 4x4-Anordnung */
static void DrawLayoutTabs(int enabled) {
    int tabs = DebugMode() ? LAYOUT_TABS : LAYOUT_COUNT;   /* 4x4 nur mit --debug */
    for (int l = 0; l < tabs; l++) {
        char b[32];
        if (l == LAYOUT_4X4) snprintf(b, sizeof b, "4x4 Anordnung"); else snprintf(b, sizeof b, "Anordnung %d", l + 1);
        if (UiButtonEx(238 + l * 190, 975, 176, 46, b, enabled, l == player.activeLayout ? 0xFFE9CC : COL_PARCH_D)) player.activeLayout = l;
    }
    UiText(DebugMode() ? 1210 : 1010, 984, 22, COL_INK, "Klick auf ein Fenster = Vollbild");
    DrawScrollIcons(1900, 1008, 46, 0, 1);
}

static void GridScreen(int *heroCanvas, int canvas) {
    if (player.activeLayout >= LAYOUT_COUNT && !DebugMode()) player.activeLayout = 0;
    if (player.activeLayout == LAYOUT_4X4) { Grid4Screen(canvas); DrawLayoutTabs(1); return; }
    int *lay = player.layouts[player.activeLayout];
    for (int c = 0; c < 4; c++) {
        int h = lay[c];
        DrawOutput(canvas);
        if (h >= 0 && heroes[h].isHero) {
            DrawHeroView(heroCanvas[c], h, 2.0);
            DrawOutput(canvas);
            DrawImageScaled(heroCanvas[c], CELL_X[c], CELL_Y[c], CELL_W, CELL_H);
        } else DrawImageScaled(HeroBG, CELL_X[c], CELL_Y[c], CELL_W, CELL_H);
    }
    DrawOutput(canvas);
    for (int c = 0; c < 4; c++) {
        int h = lay[c];
        double x = CELL_X[c], y = CELL_Y[c];
        if (h < 0 || !heroes[h].isHero) UiTextC(x + CELL_W / 2, y + CELL_H / 2 - 16, 32, 0xFFE9CC, "Leer - Held wählen");
        int inCell = UiHover(x, y, CELL_W, CELL_H);
        /* Wechsel- und Einsammeln-Knöpfe */
        int en = swapCell < 0;
        if (UiButtonEx(x + CELL_W - 128, y + 6, 122, 34, "Wechseln", en, COL_PARCH_D)) swapCell = c;
        if (h >= 0 && heroes[h].isHero) {
            int tot = HeroChestTotal(h);
            if (UiButtonEx(x + CELL_W - 166, y + 46, 160, 34, "Einsammeln", en && tot > 0, tot > 0 ? 0xFFD34D : COL_PARCH_D)) { int n; CollectChests(h, &n); Toast("%s: Kisten eingesammelt", heroes[h].name); }
            int w = HeroDeathWait(h);
            if (w >= 0 && UiButtonEx(x + CELL_W - 250, y + 86, 244, 34, "Überspringen", en, 0xE8B0A8)) HeroSkipDeath(h);
            if (en && inCell && uiClick && !uiClickUsed) { activeHero = h; screen = SCR_HERO; uiClickUsed = 1; }
        }
    }
    /* Layout-Reiter unter dem Raster */
    DrawLayoutTabs(swapCell < 0);
    /* Heldenwahl für ein Feld */
    if (swapCell >= 0) {
        int cur = lay[swapCell];
        UiFillA(0, 78, 1920, 1002, 0x000000, 150);
        UiPanel(520, 150, 880, 760);
        UiPanelTitle(520, 150, 880, "Held für dieses Feld wählen");
        int row = 0;
        for (int k = 0; k < MAX_HEROES; k++) {
            if (!heroes[k].isHero) continue;
            double bx = 544 + (row % 2) * 420, by = 210 + (row / 2) * 58;
            char lab[64]; int shownAt = -1;
            for (int q = 0; q < 4; q++) if (lay[q] == k && q != swapCell) shownAt = q;
            if (shownAt >= 0) snprintf(lab, sizeof lab, "%s Lv %d (Feld %d)", heroes[k].name, heroes[k].level, shownAt + 1);
            else snprintf(lab, sizeof lab, "%s Lv %d", heroes[k].name, heroes[k].level);
            UiFill(bx - 6, by, 6, 50, CLASS_COLORS[heroes[k].class]);
            if (UiButtonEx(bx, by, 394, 50, lab, 1, k == cur ? 0xFFE9CC : COL_PARCH_D)) {
                if (shownAt >= 0) lay[shownAt] = cur;           /* Held war schon woanders: tauschen */
                lay[swapCell] = k; swapCell = -1;
                break;
            }
            row++;
        }
        if (swapCell >= 0 && UiButtonEx(544, 800, 394, 56, "Feld leeren", 1, 0xE8B0A8)) { lay[swapCell] = -1; swapCell = -1; }
        if (swapCell >= 0 && UiButton(964, 800, 394, 56, "Abbrechen")) swapCell = -1;
    }
}

/* ================================================================== */
/* Helden-Tab                                                         */
/* ================================================================== */

static int SlotCategoryOK(int slot, const Item *it, int cls) {
    switch (slot) {
    case EQ_WEAPON:  return ICAT(it) == CAT_WEAPON && IKIND(it) == cls;
    case EQ_OFFHAND: return ICAT(it) == CAT_OFFHAND && IKIND(it) == cls;
    case EQ_HELM:    return ICAT(it) == CAT_HELM;
    case EQ_CHEST:   return ICAT(it) == CAT_CHEST;
    case EQ_GLOVES:  return ICAT(it) == CAT_GLOVES;
    case EQ_BOOTS:   return ICAT(it) == CAT_BOOTS;
    case EQ_BAG:     return ICAT(it) == CAT_BAG;
    case EQ_NECK:    return ICAT(it) == CAT_NECKLACE;
    case EQ_RING1: case EQ_RING2: return ICAT(it) == CAT_RING;
    case EQ_POT1: case EQ_POT2: case EQ_POT3: return ICAT(it) == CAT_POTION;
    case EQ_WINGS:   return ICAT(it) == CAT_WINGS;
    }
    return 0;
}

static void DrawStatLine(double x, double y, const char *label, const char *value) {
    UiText(x, y, 22, COL_MUTED, label);
    UiTextR(x + 300, y, 22, COL_INK, value);
}

static int pickSel = 0;                  /* im Rekrutierungs-Fenster markierte Klasse */

/* Platzhalter-Artwork einer Klasse (per Software erzeugt; echte Artworks folgen später):
 * Verlauf in der Klassenfarbe, Strahlen, großer Kopf des Helden mit Haupt- und Nebenwaffe */
static void DrawClassArtwork(int c, double x, double y, double w, double h) {
    unsigned col = CLASS_COLORS[c];
    for (int i = 0; i < 24; i++) UiFill(x, y + h * i / 24, w, h / 24 + 1, Mix(Mix(col, 0x101018, 0.75), Mix(col, 0xFFFFFF, 0.25), i / 23.0));
    double cx = x + w / 2, cy = y + h * 0.48;
    for (int i = -6; i <= 6; i++) UiFillA(cx + i * w * 0.07 - 10, y, 20, h, 0xFFFFFF, 18);   /* Lichtstreifen */
    UiFillA(x, y + h * 0.78, w, h * 0.22, 0x000000, 90);
    double s = w * 0.62;
    DrawImageScaled(Tex_body[c][0], (int)(cx - s / 2), (int)(cy - s / 2 - 20), (int)s, (int)s);
    DrawImageScaled(UiIcon[WEAPON_ICON[c]], (int)(x + w * 0.04), (int)(y + h * 0.52), (int)(w * 0.26), (int)(w * 0.26));
    DrawImageScaled(UiIcon[OFFHAND_ICON[c]], (int)(x + w * 0.70), (int)(y + h * 0.52), (int)(w * 0.26), (int)(w * 0.26));
    UiFill(x - 4, y - 4, w + 8, 4, COL_INK); UiFill(x - 4, y + h, w + 8, 4, COL_INK);
    UiFill(x - 4, y - 4, 4, h + 8, COL_INK); UiFill(x + w, y - 4, 4, h + 8, COL_INK);
    UiTextC(cx, y + h * 0.84, 54, 0xFFFFFF, ClassName(c));
}

/* Fullscreen-Overlay "Neuen Helden rekrutieren": links Klassen, Mitte Artwork, rechts Besonderheiten */
static void ClassPickDialog(void) {
    static const char *MAINW[CLASS_COUNT] = { "Schwert", "Stab", "Bogen", "Axt", "Dolch", "Totem", "Szepter" };
    static const char *OFFW[CLASS_COUNT]  = { "Schild", "Kugel", "Köcher", "Wurfbeil", "Wurfdolch", "Traumfänger", "Gebetbuch" };
    if (pickSel < 0 || pickSel >= CLASS_COUNT) pickSel = 0;
    UiFill(0, 78, 1920, 1002, COL_BG);
    UiPanel(20, 94, 330, 962);
    UiPanelTitle(20, 94, 330, "Heldenklasse");
    for (int c = 0; c < CLASS_COUNT; c++) {
        double y = 150 + c * 76;
        if (UiButtonEx(34, y, 302, 66, ClassName(c), 1, c == pickSel ? 0xFFE9CC : COL_PARCH_D)) pickSel = c;
        UiFill(34, y, 8, 66, CLASS_COLORS[c]);
    }
    UiText(34, 700, 20, COL_MUTED, "Name (leer = automatisch)");
    UiTextField(5002, 34, 730, 0, 302, "", newHeroName, (int)sizeof newHeroName);
    int c = pickSel;
    DrawClassArtwork(c, 380, 110, 640, 900);

    double rx = 1050, rw = 850;
    UiPanel(rx, 94, rw, 962);
    UiPanelTitle(rx, 94, rw, ClassName(c));
    UiTextWrapped(rx + 24, 144, rw - 48, 24, COL_INK, ClassDescription(c));
    double y = 232;
    UiTextf(rx + 24, y, 22, COL_INK, "%s, Reichweite %.0f", ClassIsRanged(c) ? "Fernkampf" : "Nahkampf", ClassAttackRange(c)); y += 30;
    UiTextf(rx + 24, y, 22, COL_INK, "Angriffstempo: alle %.2f s   Lauftempo: %.1f", ClassAttackInterval(c) / 60.0, ClassBaseMoveSpeed(c)); y += 30;
    UiTextf(rx + 24, y, 22, COL_INK, "Leben x%.2f   Mana x%.2f   Angriff x%.2f", ClassCfg[c].hpMul, ClassCfg[c].manaMul, ClassCfg[c].atkMul); y += 30;
    UiTextf(rx + 24, y, 22, COL_INK, "Hauptwaffe: %s   Nebenwaffe: %s", MAINW[c], OFFW[c]); y += 46;
    UiText(rx + 24, y, 24, COL_INK, "Skills"); y += 34;
    for (int i = 0; i < SKILLS_PER_CLASS; i++) {
        int id = SKILL_ID(c, i);
        const SkillDef *sk = &SkillDefs[id];
        UiFill(rx + 22, y - 2, 68, 68, COL_INK); UiFill(rx + 24, y, 64, 64, 0x20202C);
        DrawImageScaled(Tex_skillIcon[id], (int)rx + 26, (int)y + 2, 60, 60);
        UiTextf(rx + 104, y - 2, 22, COL_INK, "%s (ab Level %d)", sk->name, sk->unlock);
        UiTextWrapped(rx + 104, y + 24, rw - 130, 18, COL_MUTED, sk->desc);
        y += 74;
    }
    int canRecruit = HeroCount() < HeroSlots();
    if (UiButtonEx(rx + 24, 990, 380, 56, "Rekrutieren", canRecruit, 0xBFE3A8)) {
        int h = CreateHero(c);
        if (h >= 0) {
            if (newHeroName[0]) snprintf(heroes[h].name, sizeof heroes[h].name, "%s", newHeroName);
            StartStage(h, 0, -1); selHero = h; Toast("%s rekrutiert", heroes[h].name);
        } else Toast("Kein freier Heldenplatz");
        pickClass = 0;
    }
    if (!canRecruit) UiText(rx + 24, 954, 20, COL_BAD, "Kein freier Heldenplatz");
    if (UiButton(rx + rw - 204, 990, 180, 56, "Abbrechen")) pickClass = 0;
}

/* Entlassen in zwei Schritten (erst "Wirklich?", dann entlassen); 1 = Held wurde entlassen */
static int DismissStep(void) {
    Hero *H = &heroes[selHero];
    int equipEmpty = 1;
    for (int s = 0; s < EQ_COUNT; s++) if (!ItemIsEmpty(&H->equip[s])) equipEmpty = 0;
    if (!H->isHero || HeroCount() <= 1 || !equipEmpty) { Toast("Entlassen nur mit leerer Ausrüstung (und nicht den letzten Helden)"); return 0; }
    if (!confirmDismiss) { confirmDismiss = 1; Toast("Zum Entlassen nochmal auf den Button tippen (X)"); return 0; }
    LeaveInstance(selHero); ClearHero(selHero);
    for (int l = 0; l < LAYOUT_COUNT; l++) for (int c = 0; c < 4; c++) if (player.layouts[l][c] == selHero) player.layouts[l][c] = -1;
    selHero = FirstHero(); confirmDismiss = 0;
    return 1;
}

static void HeroesTab(void) {
    uiBlock = pickClass || upOpen;           /* offener Dialog: darunterliegende Elemente reagieren nicht */
    if (!heroes[selHero].isHero) selHero = FirstHero() < 0 ? 0 : FirstHero();
    /* Heldenliste */
    UiPanel(20, 96, 520, 960);
    UiPanelTitle(20, 96, 520, "Helden");
    int row = 0;
    double off = UiScrollBegin(&scHeroes, 24, 142, 512, 808, HeroCount() * 66 + 8);
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!heroes[h].isHero) continue;
        double y = 148 + row * 66 - off;
        int sel = (h == selHero);
        UiFill(28, y, 504, 60, sel ? 0xFFE9CC : COL_PARCH_D);
        UiFill(28, y, 10, 60, CLASS_COLORS[heroes[h].class]);
        UiTextf(50, y + 4, 26, COL_INK, "%s", heroes[h].name);
        UiTextf(50, y + 33, 20, COL_MUTED, "Lv %d  %s", heroes[h].level, heroes[h].stage >= 0 ? Stages[heroes[h].stage].name : "im Lager");
        if (heroes[h].hp <= 0) UiTextR(520, y + 4, 22, COL_BAD, "gefallen");
        else if (HeroChestTotal(h) > 0) UiTextf(400, y + 4, 22, COL_GOLD, "%d Kisten", HeroChestTotal(h));
        if (UiHover(28, y, 504, 60) && uiClick && !uiClickUsed) { selHero = h; selSlot = -1; confirmDismiss = 0; uiClickUsed = 1; }
        row++;
    }
    UiScrollEnd();
    if (UiButtonEx(36, 996, 488, 46, "+ Neuen Helden rekrutieren", HeroCount() < HeroSlots(), 0xBFE3A8)) { pickClass = 1; pickSel = 0; newHeroName[0] = 0; }
    if (HeroCount() >= HeroSlots()) UiText(40, 960, 20, COL_MUTED, "Mehr Plätze: Spieler-Level steigern");

    if (!heroes[selHero].isHero) { UiText(600, 200, 32, COL_INK, "Noch kein Held. Erstelle deinen ersten Helden!"); return; }
    Hero *H = &heroes[selHero];

    /* Kopf */
    UiPanel(560, 96, 1340, 130);
    UiFill(560, 96, 14, 130, CLASS_COLORS[H->class]);
    UiTextField(5001, 590, 100, 0, 330, "", H->name, (int)sizeof H->name);
    UiTextf(590, 150, 24, COL_MUTED, "%s - Level %d", ClassName(H->class), H->level);
    UiBar(590, 190, 420, 16, H->level >= HERO_MAX_LEVEL ? 1 : H->xp / XpNeeded(H->level), 0xD9A400);
    { char a[32], b[32]; FormatNumber(H->xp, a, sizeof a); FormatNumber(XpNeeded(H->level), b, sizeof b); UiTextf(1020, 186, 20, COL_INK, "EP %s / %s", a, b); }
    if (UiButton(1240, 108, 200, 46, "Vollbild")) { activeHero = selHero; screen = SCR_HERO; }
    if (UiButtonEx(1456, 108, 200, 46, H->autopilotEnabled ? "Autopilot: AN" : "Autopilot: AUS", 1, H->autopilotEnabled ? 0xBFE3A8 : 0xE8B0A8)) { H->autopilotEnabled = !H->autopilotEnabled; H->manualTimer = 0; }
    if (UiButton(1672, 108, 214, 46, "Karte wählen")) { screen = SCR_MENU; menuTab = TAB_MAPS; mapHeroA = selHero; }
    if (UiButton(1240, 166, 200, 46, H->autoNext ? "Auto-Weiter: AN" : "Auto-Weiter: AUS")) H->autoNext = !H->autoNext;
    if (UiButton(1672, 166, 214, 46, H->mainOnly ? "Nur Hauptweg" : "Alle Abzweige")) H->mainOnly = !H->mainOnly;
    { int w = HeroDeathWait(selHero); if (w >= 0) {
        UiTextf(1240, 224, 18, COL_INK, "Gefallen: Neustart in %d:%02d", w / 60, w % 60);
        if (UiButton(1672, 224, 214, 40, "Überspringen")) HeroSkipDeath(selHero);
    } }
    int equipEmpty = 1;
    for (int s = 0; s < EQ_COUNT; s++) if (!ItemIsEmpty(&H->equip[s])) equipEmpty = 0;
    if (!equipEmpty) { confirmDismiss = 0; UiText(590, 208, 16, COL_MUTED, "Entlassen nur mit leerer Ausrüstung (Button \"Alles ablegen\")"); }
    if (UiButtonEx(1456, 166, 200, 46, confirmDismiss ? "Wirklich?" : "Entlassen", HeroCount() > 1 && equipEmpty, confirmDismiss ? 0xE8B0A8 : COL_PARCH_D)) {
        if (DismissStep()) return;
    }
    UiText(930, 104, 18, COL_MUTED, "Sammelt Kisten (Klick = an/aus)");
    for (int t = 0; t < TIER_COUNT; t++) {
        double tx = 930 + t * 46, ty = 130;
        int on = (H->chestMask >> t) & 1;
        UiFill(tx - 2, ty - 2, 40, 40, COL_INK);
        UiFill(tx, ty, 36, 36, on ? TierColor(t) : 0x8A8278);
        if (!on) UiText(tx + 8, ty + 2, 30, 0x3A332B, "x");
        if (UiHover(tx, ty, 36, 36)) {
            UiFrame(tx - 3, ty - 3, 42, 42, 2, 0xFFFFFF);
            if (uiClick && !uiClickUsed) { uiClickUsed = 1; H->chestMask ^= 1u << t; }
        }
    }

    /* Ausrüstung */
    UiPanel(560, 246, 640, 520);
    UiPanelTitle(560, 246, 640, "Ausrüstung");
    static const int LAYOUT_SLOTS[4][4] = {
        { EQ_HELM, EQ_CHEST, EQ_GLOVES, EQ_BOOTS },
        { EQ_WEAPON, EQ_OFFHAND, EQ_BAG, EQ_WINGS },
        { EQ_NECK, EQ_RING1, EQ_RING2, -1 },
        { EQ_POT1, EQ_POT2, EQ_POT3, -1 } };
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        int slot = LAYOUT_SLOTS[r][c];
        if (slot < 0) continue;
        double x = 596 + c * 150, y = 306 + r * 110;
        int res = UiItemSlot(x, y, 84, &H->equip[slot], slot == selSlot);
        UiTextC(x + 42, y + 86, 18, COL_MUTED, EQ_NAMES[slot]);
        if (res == 1) selSlot = (selSlot == slot) ? -1 : slot;
        if (res == 2 && !ItemIsEmpty(&H->equip[slot])) { if (HeroUnequip(selHero, slot)) Toast("Abgelegt"); else Toast("Inventar voll"); }
    }
    /* Touch hat keinen Rechtsklick: Ablegen per Button (in den freien Feldern neben Ringen/Tränken) */
    if (selSlot >= 0 && !ItemIsEmpty(&H->equip[selSlot])) {
        if (UiButtonEx(1022, 546, 170, 56, "Ablegen", 1, 0xA8D0F0)) {
            if (HeroUnequip(selHero, selSlot)) { Toast("Abgelegt"); selSlot = -1; } else Toast("Inventar voll");
        }
    }
    {
        int worn = 0;
        for (int s = 0; s < EQ_COUNT; s++) if (!ItemIsEmpty(&H->equip[s])) worn++;
        if (UiButtonEx(1022, 656, 170, 56, "Alles ablegen", worn > 0, 0xA8D0F0)) {
            if (worn > InvFreeSlots()) Toast("Nicht genug freie Inventarplätze (%d nötig)", worn);
            else {
                for (int s = 0; s < EQ_COUNT; s++) HeroUnequip(selHero, s);
                selSlot = -1; Toast("Alles abgelegt");
            }
        }
    }
    /* Werte */
    UiPanel(1220, 246, 680, 520);
    UiPanelTitle(1220, 246, 680, "Werte");
    char b[48]; double y = 300;
    FormatNumber(H->atk, b, sizeof b); DrawStatLine(1244, y, "Angriff", b); y += 30;
    FormatNumber(H->def, b, sizeof b); DrawStatLine(1244, y, "Rüstung", b); y += 30;
    FormatNumber(H->hpMax, b, sizeof b); DrawStatLine(1244, y, "Leben", b); y += 30;
    FormatNumber(H->manaMax, b, sizeof b); DrawStatLine(1244, y, "Mana", b); y += 30;
    snprintf(b, sizeof b, "%.1f%% (x%.1f)", H->crit, H->critMul); DrawStatLine(1244, y, "Krit. Treffer", b); y += 30;
    snprintf(b, sizeof b, "%.0f%%", H->atkSpeed * 100); DrawStatLine(1244, y, "Angriffstempo", b); y += 30;
    snprintf(b, sizeof b, "%.1f", H->moveSpeed); DrawStatLine(1244, y, "Lauftempo", b); y += 30;
    snprintf(b, sizeof b, "%.1f / s", H->manaRegen); DrawStatLine(1244, y, "Manaregeneration", b); y += 30;
    snprintf(b, sizeof b, "%.1f / s", H->hpRegen); DrawStatLine(1244, y, "Lebensregeneration", b); y += 30;
    snprintf(b, sizeof b, "%d", H->capacity); DrawStatLine(1244, y, "Kistenkapazität", b); y += 30;
    snprintf(b, sizeof b, "%.0f%%", H->block); DrawStatLine(1244, y, "Schadensreduktion", b); y += 30;
    snprintf(b, sizeof b, "%lld", H->kills); DrawStatLine(1244, y, "Besiegte Gegner", b);
    /* Aktionen für den gewählten Slot */
    if (selSlot >= 0 && !ItemIsEmpty(&H->equip[selSlot])) {
        if (ItemStoneKind(&H->equip[selSlot]) >= 0 &&
            UiButtonEx(1560, 590, 320, 46, "Verstärken", 1, 0xBFE3A8)) { upOpen = 1; upLast = 0; }
    }
    /* Skills */
    UiPanel(560, 786, 1340, 270);
    UiPanelTitle(560, 786, 1340, "Skills (bis zu 4 zugewiesen - Tasten Q W E R)");
    for (int i = 0; i < SKILLS_PER_CLASS; i++) {
        int id = SKILL_ID(H->class, i);
        const SkillDef *sk = &SkillDefs[id];
        double x = 580 + (i % 3) * 440, yy = 836 + (i / 3) * 100;
        int unlocked = SkillUnlocked(selHero, id), assigned = -1;
        for (int s = 0; s < 4; s++) if (H->skillSlots[s] == id) assigned = s;
        UiFill(x - 2, yy - 2, 424, 90, COL_INK);
        UiFill(x, yy, 420, 86, assigned >= 0 ? 0xE0F0C8 : (unlocked ? COL_PARCH_L : 0xBDB3A3));
        UiText(x + 8, yy + 3, 24, unlocked ? COL_INK : COL_MUTED, sk->name);
        UiText(x + 8, yy + 32, 18, COL_MUTED, sk->desc);
        if (unlocked) UiTextf(x + 8, yy + 58, 18, COL_INK, "Mana %d   Abklingzeit %.1fs", SkillManaCost(selHero, sk), sk->cd / 60.0);
        else UiTextf(x + 8, yy + 58, 18, COL_BAD, "Ab Level %d", sk->unlock);
        if (assigned >= 0) UiTextR(x + 410, yy + 3, 26, COL_GOOD, assigned == 0 ? "[Q]" : (assigned == 1 ? "[W]" : (assigned == 2 ? "[E]" : "[R]")));
        if (selSlot < 0 && unlocked && UiHover(x, yy, 420, 86) && uiClick && !uiClickUsed) {
            uiClickUsed = 1;
            if (assigned >= 0) H->skillSlots[assigned] = -1;
            else {
                int placed = 0;
                for (int s = 0; s < 4 && !placed; s++) if (H->skillSlots[s] < 0) { H->skillSlots[s] = id; placed = 1; }
                if (!placed) Toast("Alle 4 Skill-Plätze belegt - erst einen abwählen");
            }
        }
    }
    /* Auswahl-Liste für den gewählten Slot */
    if (selSlot >= 0) {
        double px = 596, py = 790;
        UiFill(556, 782, 1348, 278, COL_INK); UiFill(560, 786, 1340, 270, COL_PARCH);
        UiPanelTitle(560, 786, 1340, "Passende Gegenstände im Inventar");
        static int lastSlot = -2; if (lastSlot != selSlot) { scEquipPick.off = 0; lastSlot = selSlot; }
        int total = 0;
        for (int i = 0; i < MAX_INV; i++) if (!ItemIsEmpty(&player.inv[i]) && SlotCategoryOK(selSlot, &player.inv[i], H->class)) total++;
        double poff = UiScrollBegin(&scEquipPick, 560, 842, 1340, 204, ((total + 8) / 9) * 100 + 8);
        int n = 0;
        for (int i = 0; i < MAX_INV; i++) {
            Item *it = &player.inv[i];
            if (ItemIsEmpty(it) || !SlotCategoryOK(selSlot, it, H->class)) continue;
            double x = px + (n % 9) * 140, yy = py + 56 + (n / 9) * 100 - poff;
            const char *prob = HeroEquipProblem(selHero, it);
            int res = UiItemSlot(x, yy, 72, it, 0);
            if (prob) { UiFillA(x, yy, 72, 72, 0x000000, 130); UiText(x + 78, yy + 4, 16, COL_BAD, "Lv"); UiTextf(x + 78, yy + 24, 18, COL_BAD, "%d", ItemRequiredLevel(it)); }
            else UiTextf(x + 78, yy + 4, 18, COL_INK, "Lv %d", ItemRequiredLevel(it));
            if (res == 1) { if (prob) Toast("%s", prob); else { HeroEquip(selHero, i, selSlot); Toast("Angelegt"); } }
            n++;
        }
        UiScrollEnd();
        if (n == 0) UiText(600, 860, 24, COL_MUTED, "Nichts Passendes im Inventar (Herstellen oder Kisten).");
        if (UiButton(1730, 790, 160, 34, "Schließen")) selSlot = -1;
    }
    uiBlock = 0;
    if (pickClass) ClassPickDialog();
}

/* Verstärkungs-Overlay: ein Item mit passendem Verstärkungsstein aufwerten */
static Item *UpgradeTarget(void) {
    if (upOpen == 1 && selSlot >= 0 && selSlot < EQ_COUNT && heroes[selHero].isHero) return &heroes[selHero].equip[selSlot];
    if (upOpen == 2 && selInv >= 0 && selInv < MAX_INV) return &player.inv[selInv];
    return NULL;
}

/* gleicher Item-String (bei Ausrüstung zusätzlich gleiches Item-Level) wie das gewählte Item */
static int SameItemKind(const Item *sel, const Item *o) {
    if (ItemIsEmpty(sel) || ItemIsEmpty(o) || strncmp(sel->id, o->id, sizeof sel->id) != 0) return 0;
    if (!ItemDisassemble(o, &(DisassemblyResult){0})) return 0;
    if (ItemStoneKind(sel) >= 0 && sel->value != o->value) return 0;
    return 1;
}
static void DisassembleSame(int selIdx) {
    Item ref = player.inv[selIdx]; int done = 0, full = 0;
    for (int i = 0; i < MAX_INV; i++) if (SameItemKind(&ref, &player.inv[i])) { if (DisassembleItem(i)) done++; else { full = 1; break; } }
    if (full) Toast("%d zerlegt - nicht genug freie Inventarplätze", done); else Toast("%d Gegenstände zerlegt", done);
}

/* Massen-Zerlegen: Filter nach Stufe und Art; aufgewertete Items nur auf ausdrücklichen Wunsch */
static int massTier[TIER_COUNT] = { 1, 1, 0, 0, 0, 0 };
static int massCat[6] = { 1, 1, 1, 1, 0, 0 };          /* Waffen+Nebenwaffen, Rüstung, Beutel, Tränke, Schmuck, Flügel */
static int massLeveled = 0;
static int massLvlOn = 0; static char massLvlBuf[8] = "1";   /* nur Gegenstände bis zu diesem Helden-Mindestlevel */
static int MassMatch(const Item *it) {
    DisassemblyResult r;
    if (ItemIsEmpty(it) || !ItemDisassemble(it, &r) || !massTier[ITIER(it)]) return 0;
    if (!massLeveled && ItemStoneKind(it) >= 0 && it->value > 0) return 0;
    if (massLvlOn && ItemRequiredLevel(it) > atoi(massLvlBuf)) return 0;
    switch (ICAT(it)) {
    case CAT_WEAPON: case CAT_OFFHAND: return massCat[0];
    case CAT_HELM: case CAT_CHEST: case CAT_GLOVES: case CAT_BOOTS: return massCat[1];
    case CAT_BAG: return massCat[2];
    case CAT_POTION: return massCat[3];
    case CAT_RING: case CAT_NECKLACE: return massCat[4];
    case CAT_WINGS: return massCat[5];
    }
    return 0;
}
static void MassDialog(void) {
    UiFillA(0, 78, 1920, 1002, 0x000000, 150);
    double x0 = 460, y0 = 130, w = 1000, h = 820;
    UiPanel(x0, y0, w, h);
    UiPanelTitle(x0, y0, w, "Massen-Zerlegen");
    UiText(x0 + 30, y0 + 64, 22, COL_INK, "Stufen:");
    for (int t = 0; t < TIER_COUNT; t++) UiCheck(x0 + 30 + (t % 3) * 300, y0 + 100 + (t / 3) * 44, TierName(t), &massTier[t]);
    UiText(x0 + 30, y0 + 214, 22, COL_INK, "Gegenstände:");
    static const char *CN[6] = { "Waffen / Nebenwaffen", "Rüstung", "Beutel", "Tränke", "Ringe / Halsketten", "Flügel" };
    for (int c = 0; c < 6; c++) UiCheck(x0 + 30 + (c % 3) * 300, y0 + 250 + (c / 3) * 44, CN[c], &massCat[c]);
    UiCheck(x0 + 30, y0 + 346, "Auch aufgewertete Gegenstände (Item-Level > 0)", &massLeveled);
    UiCheck(x0 + 30, y0 + 392, "Nur Gegenstände bis Helden-Mindestlevel:", &massLvlOn);
    UiTextField(5003, x0 + 560, y0 + 388, 0, 90, "", massLvlBuf, sizeof massLvlBuf);
    int count = 0, mats[MAT_COUNT] = {0}, stones = 0; double gold = 0;
    for (int i = 0; i < MAX_INV; i++) {
        DisassemblyResult r;
        if (!MassMatch(&player.inv[i]) || !ItemDisassemble(&player.inv[i], &r)) continue;
        count++; mats[r.matKind] += r.matAmount; gold += r.gold; stones += r.stones;
    }
    char gb[32]; FormatNumber(gold, gb, sizeof gb);
    UiTextf(x0 + 30, y0 + 450, 26, COL_INK, "%d Gegenstände werden zerlegt", count);
    double y = y0 + 490;
    for (int k = 0; k < MAT_COUNT; k++) if (mats[k]) {
        Item m = ItemMakeMaterial(k, mats[k]); char nm[48], b[32]; ItemName(&m, nm, sizeof nm); FormatNumber(mats[k], b, sizeof b);
        UiTextf(x0 + 30, y, 22, COL_INK, "%sx %s", b, nm); y += 30;
    }
    UiTextf(x0 + 30, y, 22, COL_INK, "%s Gold", gb); y += 30;
    if (stones) UiTextf(x0 + 30, y, 22, COL_INK, "%d Verstärkungssteine", stones);
    UiText(x0 + 30, y0 + h - 130, 18, COL_MUTED, "Boss- und legendäre Gegenstände, Schmuck und Flügel sind standardmäßig abgewählt.");
    if (UiButtonEx(x0 + 30, y0 + h - 90, 420, 60, "Jetzt zerlegen", count > 0, 0xBFE3A8)) {
        int done = 0;
        for (int i = 0; i < MAX_INV; i++) if (MassMatch(&player.inv[i]) && DisassembleItem(i)) done++;
        selInv = -1;
        Toast("%d Gegenstände zerlegt", done);
    }
    if (UiButton(x0 + w - 230, y0 + h - 90, 200, 60, "Schließen")) upOpen = 0;
}

/* Auto-Zerlegen: Ausrüstung der gewählten Stufen wird beim Öffnen von Kisten sofort zerlegt (Material und Gold gehen ins Inventar) */
static void AutoDisDialog(void) {
    UiFillA(0, 78, 1920, 1002, 0x000000, 150);
    double x0 = 560, y0 = 230, w = 800, h = 560;
    UiPanel(x0, y0, w, h);
    UiPanelTitle(x0, y0, w, "Auto-Zerlegen");
    UiText(x0 + 30, y0 + 64, 22, COL_INK, "Beim Öffnen von Kisten (Einsammeln, Taste G) sofort zerlegen:");
    int on[TIER_COUNT];
    for (int t = 0; t < TIER_COUNT; t++) on[t] = (player.autoDisMask >> t) & 1;
    for (int t = 0; t < TIER_COUNT; t++) UiCheck(x0 + 60 + (t % 2) * 340, y0 + 120 + (t / 2) * 56, TierName(t), &on[t]);
    unsigned int m = 0; for (int t = 0; t < TIER_COUNT; t++) if (on[t]) m |= 1u << t;
    player.autoDisMask = m;
    UiText(x0 + 30, y0 + 320, 18, COL_MUTED, "Gilt für Ausrüstung, Beutel, Tränke und Schmuck der gewählten Stufen.");
    UiText(x0 + 30, y0 + 346, 18, COL_MUTED, "Materialien und Verstärkungssteine bleiben immer erhalten.");
    UiText(x0 + 30, y0 + 372, 18, COL_MUTED, "Die Einstellung wird im Spielstand gespeichert.");
    if (UiButton(x0 + w / 2 - 100, y0 + h - 90, 200, 60, "Schließen")) upOpen = 0;
}

static void UpgradeDialog(void) {
    Item *it = UpgradeTarget();
    if (!it || ItemIsEmpty(it) || ItemStoneKind(it) < 0) { upOpen = 0; return; }
    UiFillA(0, 78, 1920, 1002, 0x000000, 150);
    double x0 = 560, y0 = 200, w = 800, h = 640;
    UiPanel(x0, y0, w, h);
    UiPanelTitle(x0, y0, w, "Verstärkung");
    char nm[64], b[64]; ItemName(it, nm, sizeof nm);
    UiItemIcon(x0 + 30, y0 + 70, 110, it);
    UiText(x0 + 160, y0 + 74, 30, COL_INK, nm);
    int lvl = it->value, sk = ItemStoneKind(it), tier = ITIER(it);
    UiTextf(x0 + 160, y0 + 118, 24, COL_INK, "Item-Level: %d / %d", lvl, ITEM_NORMAL_MAX_LEVEL);
    int have = InvStoneCount(sk, tier);
    Item st = ItemMakeStack(CAT_STONE, tier, sk, 1);
    char sn[64]; ItemName(&st, sn, sizeof sn);
    UiItemIcon(x0 + 30, y0 + 220, 80, &st);
    UiText(x0 + 130, y0 + 226, 26, COL_INK, sn);
    UiTextf(x0 + 130, y0 + 262, 22, have > 0 ? COL_INK : COL_BAD, "Im Inventar: %d", have);
    int can = ItemCanLevel(it);
    if (!can) UiText(x0 + 30, y0 + 340, 24, COL_MUTED, "Maximales Item-Level erreicht.");
    else {
        UiTextf(x0 + 30, y0 + 340, 26, COL_INK, "Erfolgschance: %.0f %%", ItemUpgradeChance(it));
        if (lvl == ITEM_NORMAL_MAX_LEVEL - 1) UiTextf(x0 + 30, y0 + 376, 22, COL_INK, "Bei Erfolg %.0f %% Chance auf Sprung auf Level %d", cfg.level_skip_chance, ITEM_MAX_LEVEL);
        UiText(x0 + 30, y0 + 410, 20, COL_MUTED, "Jeder Versuch verbraucht einen Stein. Bei Misserfolg bleibt das Level erhalten.");
    }
    if (upLast == 1) UiText(x0 + 30, y0 + 460, 26, 0x2E8B3A, "Verstärkung gelungen!");
    else if (upLast == 2) UiText(x0 + 30, y0 + 460, 26, COL_BAD, "Fehlgeschlagen - der Stein ist verbraucht.");
    (void)b;
    if (UiButtonEx(x0 + 30, y0 + h - 90, 360, 60, "Verstärken", can && have > 0, 0xBFE3A8)) {
        int r = UpgradeItemPtr(it);
        upLast = r == UP_OK ? 1 : r == UP_FAIL ? 2 : 0;
        if (upOpen == 1) RecalcHero(selHero);
    }
    if (UiButton(x0 + w - 230, y0 + h - 90, 200, 60, "Schließen")) upOpen = 0;
}

/* ================================================================== */
/* Inventar-Tab                                                       */
/* ================================================================== */

#define INV_COLS 14
#define INV_SIZE 60

static void InventoryTab(void) {
    uiBlock = upOpen;
    UiPanel(20, 96, INV_COLS * 70 + 28, 960);
    UiPanelTitle(20, 96, INV_COLS * 70 + 28, "Inventar");
    UiTextf(300, 102, 22, COL_INK, "%d / %d belegt", MAX_INV - InvFreeSlots(), MAX_INV);
    if (UiButton(560, 100, 300, 34, "Massen-Zerlegen")) upOpen = 3;
    for (int i = 0; i < MAX_INV; i++) {
        double x = 34 + (i % INV_COLS) * 70, y = 152 + (i / INV_COLS) * 70;
        int res = UiItemSlot(x, y, INV_SIZE, &player.inv[i], i == selInv);
        if (res == 1) selInv = (selInv == i) ? -1 : i;
        if (res == 2 && !ItemIsEmpty(&player.inv[i]) && heroes[selHero].isHero) {
            if (!HeroEquipProblem(selHero, &player.inv[i])) { HeroEquip(selHero, i, -1); Toast("Angelegt"); }
            else Toast("%s", HeroEquipProblem(selHero, &player.inv[i]));
        }
    }
    UiText(34, 1018, 18, COL_MUTED, "Linksklick: auswählen   Rechtsklick: an gewählten Helden anlegen");
    {   /* aktive Schriftrollen mit Restzeit */
        char sb[200] = ""; long long now = (long long)time(NULL);
        for (int k = 0; k < SCR_COUNT; k++) if (player.scrollUntil[k] > now) {
            long long r = player.scrollUntil[k] - now; char one[64];
            snprintf(one, sizeof one, "%s%s %lld:%02lld h", sb[0] ? "   " : "", ScrollName(k), r / 3600, (r / 60) % 60);
            strncat(sb, one, sizeof sb - strlen(sb) - 1);
        }
        UiText(34, 1040, 18, COL_INK, sb[0] ? sb : "Keine Schriftrolle aktiv");
    }

    double rx = 20 + INV_COLS * 70 + 56, rw = 1900 - rx;
    /* gewähltes Item */
    UiPanel(rx, 96, rw, 400);
    UiPanelTitle(rx, 96, rw, "Gegenstand");
    if (selInv >= 0 && !ItemIsEmpty(&player.inv[selInv])) {
        Item *it = &player.inv[selInv];
        char nm[64], lines[14][72]; ItemName(it, nm, sizeof nm);
        UiItemIcon(rx + 14, 150, 90, it);
        UiText(rx + 120, 150, 28, COL_INK, nm);
        int n = ItemDescribe(it, lines, 14);
        for (int i = 0; i < n && i < 5; i++) UiText(rx + 120, 186 + i * 24, 19, i == 0 ? COL_MUTED : COL_INK, lines[i]);
        double by = 410;
        char lab[160], b[32];
        if (ICAT(it) == CAT_SCROLL) {
            if (UiButtonEx(rx + 14, by - 108, 474, 44, "Benutzen", 1, 0xBFE3A8)) { UseScroll(selInv); Toast("Schriftrolle benutzt"); if (ItemIsEmpty(&player.inv[selInv])) selInv = -1; }
        } else if (UiButtonEx(rx + 14, by - 108, 474, 44, "Verstärken", ItemStoneKind(it) >= 0, 0xBFE3A8)) { upOpen = 2; upLast = 0; }
        DisassemblyResult dr;
        if (ItemDisassemble(it, &dr)) {
            if (UiButton(rx + 258, by, 230, 44, "Zerlegen")) { if (DisassembleItem(selInv)) Toast("Zerlegt"); else Toast("Nicht genug freie Inventarplätze"); }
            int same = 0; for (int i = 0; i < MAX_INV; i++) if (SameItemKind(it, &player.inv[i])) same++;
            char sl[48]; snprintf(sl, sizeof sl, "Gleiches zerlegen (%d)", same);
            if (UiButton(rx + 14, by, 230, 44, sl)) DisassembleSame(selInv);
            Item mm = ItemMakeMaterial(dr.matKind, dr.matAmount); char mn[48], gb[32]; ItemName(&mm, mn, sizeof mn); FormatNumber(dr.gold, gb, sizeof gb);
            if (dr.stones > 0) snprintf(b, sizeof b, " + %dx Stein", dr.stones); else b[0] = 0;
            snprintf(lab, sizeof lab, "Ergibt: %dx %s, %s Gold%s", dr.matAmount, mn, gb, b);
            UiText(rx + 14, by + 52, 18, COL_MUTED, lab);
        }
        const char *prob = heroes[selHero].isHero ? HeroEquipProblem(selHero, it) : "Kein Held";
        snprintf(lab, sizeof lab, "Anlegen: %s", heroes[selHero].isHero ? heroes[selHero].name : "-");
        if (UiButtonEx(rx + 14, by - 54, 474, 44, lab, prob == NULL, 0xA8D0F0)) { HeroEquip(selHero, selInv, -1); selInv = -1; Toast("Angelegt"); }
        else if (prob && ICAT(it) != CAT_MATERIAL) UiText(rx + 500, by - 44, 18, COL_BAD, prob);
    } else UiText(rx + 14, 160, 22, COL_MUTED, "Gegenstand anklicken");

    /* Kisten */
    UiPanel(rx, 516, rw, 420);
    UiPanelTitle(rx, 516, rw, "Kisten der Helden");
    int row = 0;
    double off = UiScrollBegin(&scChests, rx + 4, 560, rw - 8, 312, HeroCount() * 42 + 4);
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!heroes[h].isHero) continue;
        double y = 570 + row * 42 - off;
        UiTextf(rx + 14, y + 6, 22, COL_INK, "%s", heroes[h].name);
        double x = rx + 200;
        for (int t = 0; t < TIER_COUNT; t++) {
            UiFill(x, y + 2, 26, 30, TierColor(t));
            UiTextf(x + 30, y + 6, 20, COL_INK, "%d", heroes[h].chests[t]);
            x += 70;
        }
        UiTextf(x + 4, y + 6, 20, COL_MUTED, "%d/%d", HeroChestTotal(h), heroes[h].capacity);
        row++;
    }
    UiScrollEnd();
    if (UiButton(rx + 14, 880, rw - 28 - 200, 46, "Alle Kisten einsammeln (G)")) CollectAllChests();
    if (UiButtonEx(rx + rw - 14 - 190, 880, 190, 46, "Auto-Zerlegen", 1, player.autoDisMask ? 0xFFD34D : COL_PARCH_D)) upOpen = 4;

    UiPanel(rx, 956, rw, 100);
    if (UiButton(rx + 14, 976, (rw - 42) / 2, 56, "Sortieren")) { InvSort(); selInv = -1; }
    UiTextf(rx + 24 + (rw - 42) / 2, 986, 20, COL_MUTED, "Material wird gestapelt.");
    UiTextf(rx + 24 + (rw - 42) / 2, 1010, 18, COL_MUTED, "Zerlegen liefert Material und Gold");
}

/* ================================================================== */
/* Herstellen-Tab                                                      */
/* ================================================================== */

static const char *CRAFT_TABS[5] = { "Hauptwaffen", "Nebenwaffen", "Rüstung", "Schmuck/Tränke", "Verbrauchsmaterial" };
static const char *ARMOR_PART_NAMES[4] = { "Helm", "Bauchpanzer", "Handschuhe", "Stiefel" };
static const char *MATGROUP_NAMES[3] = { "Herstellungsmaterial", "Verstärkungssteine", "Schmuck-Verstärkungssteine" };

/* Rezeptgruppe der gewählten Reiter (-1: keine) */
static int CraftGroup(void) {
    switch (craftCat) {
    case 0: return CG_WEAPON;
    case 1: return CG_OFFHAND;
    case 2: return CG_ARMOR;
    case 4: return CG_MATERIAL + (craftClass < 0 ? 0 : craftClass > 2 ? 2 : craftClass);
    }
    return -1;
}

static void CraftingTab(void) {
    for (int i = 0; i < 5; i++)
        if (UiButtonEx(20 + i * 210, 96, 202, 40, CRAFT_TABS[i], 1, i == craftCat ? 0xFFE9CC : COL_PARCH_D)) { craftCat = i; craftClass = 0; craftSel = -1; scCraft.off = 0; }
    int group = CraftGroup();
    /* linke Liste: Heldenklasse, Rüstungsteil bzw. Materialgruppe */
    UiPanel(20, 146, 300, 910);
    int nSub = craftCat <= 1 ? CLASS_COUNT : craftCat == 2 ? 4 : craftCat == 4 ? 3 : 0;
    UiPanelTitle(20, 146, 300, craftCat <= 1 ? "Heldenklasse" : craftCat == 2 ? "Rüstungsteil" : craftCat == 4 ? "Gruppe" : "-");
    for (int i = 0; i < nSub; i++) {
        const char *nm = craftCat <= 1 ? ClassName(i) : craftCat == 2 ? ARMOR_PART_NAMES[i] : MATGROUP_NAMES[i];
        if (UiButtonEx(34, 202 + i * 62, 272, 52, nm, 1, i == craftClass ? 0xFFE9CC : COL_PARCH_D)) { craftClass = i; craftSel = -1; scCraft.off = 0; }
    }
    if (craftCat <= 2) UiText(34, 202 + nSub * 62 + 10, 17, COL_MUTED, "Die Rezepte sind für alle gleich.");
    UiText(34, 990, 17, COL_MUTED, "Verstärken: Inventar oder Held.");
    UiText(34, 1014, 17, COL_MUTED, "Zerlegen: im Inventar.");

    UiPanel(340, 146, 1000, 910);
    UiPanelTitle(340, 146, 1000, CRAFT_TABS[craftCat]);
    int list[MAX_CRAFT_RECIPES], n = 0;
    if (group >= 0) for (int i = 0; i < CraftRecipeCount; i++) if (CraftRecipes[i].group == group) list[n++] = i;
    if (group < 0) UiText(370, 220, 26, COL_MUTED, "Schmuck und Tränke lassen sich noch nicht herstellen - kommt später.");
    double off = UiScrollBegin(&scCraft, 350, 200, 980, 850, n * 84 + 8);
    for (int k = 0; k < n; k++) {
        const CraftRecipe *c = &CraftRecipes[list[k]];
        Item out = CraftOutput(c, craftClass);
        if (ItemIsEmpty(&out)) continue;
        double y = 206 + k * 84 - off;
        int sel = craftSel == list[k];
        UiFill(356, y, 950, 76, sel ? 0xFFE9CC : Mix(TierColor(ITIER(&out)), 0xFFFFFF, 0.6));
        UiFill(356, y, 10, 76, TierColor(ITIER(&out)));
        Recipe r; CraftRecipeToRecipe(c, &r);
        UiItemSlot(376, y + 4, 68, &out, sel);
        int rowHit = UiHover(356, y, 950, 76) && uiMY >= 200 && uiMY < 1050;
        char nm[64]; ItemName(&out, nm, sizeof nm);
        UiText(460, y + 8, 24, COL_INK, nm);
        if (c->group == CG_WEAPON || c->group == CG_ARMOR) UiTextf(460, y + 42, 18, COL_MUTED, "Benötigtes Helden-Level: %d", ItemRequiredLevel(&out));
        Item m = r.mats[0]; char mn[48]; ItemName(&m, mn, sizeof mn);
        char gb[32]; FormatNumber(c->gold, gb, sizeof gb);
        UiTextf(900, y + 24, 22, RecipeAffordable(&r) ? COL_GOOD : COL_INK, "%dx %s / %s Gold", c->inAmount, mn, gb);
        if (rowHit && uiClick && !uiClickUsed) { uiClickUsed = 1; if (craftSel != list[k]) craftQty = 1; craftSel = list[k]; }
    }
    UiScrollEnd();
    /* Rezept */
    UiPanel(1360, 146, 540, 910);
    UiPanelTitle(1360, 146, 540, "Rezept");
    if (craftSel >= 0 && craftSel < CraftRecipeCount && CraftRecipes[craftSel].group == group) {
        const CraftRecipe *c = &CraftRecipes[craftSel];
        Item it = CraftOutput(c, craftClass);
        char nm[64], lines[14][72]; ItemName(&it, nm, sizeof nm);
        UiItemIcon(1380, 200, 90, &it);
        UiText(1486, 204, 26, COL_INK, nm);
        int nl = ItemDescribe(&it, lines, 14);
        for (int k = 1; k < nl && k < 10; k++) UiText(1486, 238 + (k - 1) * 22, 18, COL_INK, lines[k]);
        Recipe r; CraftRecipeToRecipe(c, &r);
        double y = 490;
        UiText(1380, y, 24, COL_INK, "Benötigt:"); y += 36;
        Item m = r.mats[0]; m.value = 1;
        int have = InvCountItem(&m);
        int stackOut = ItemIsStackable(&it);
        /* Höchstmenge: Material/Steine, Gold, freie Plätze (nicht stapelbare Ergebnisse) */
        int maxQ = have / r.mats[0].value;
        if (r.gold > 0) { double g = player.gold / r.gold; if (g < maxQ) maxQ = (int)g; }
        if (!stackOut && InvFreeSlots() < maxQ) maxQ = InvFreeSlots();
        if (maxQ > 9999) maxQ = 9999;
        if (craftQty > maxQ) craftQty = maxQ > 0 ? maxQ : 1;
        int q = craftQty;
        UiItemIcon(1380, y, 56, &m);
        char mn[48]; ItemName(&m, mn, sizeof mn);
        UiTextf(1450, y + 4, 22, COL_INK, "%dx %s", r.mats[0].value * q, mn);
        UiTextf(1450, y + 28, 20, have >= r.mats[0].value * q ? COL_GOOD : COL_BAD, "im Inventar: %d", have);
        y += 70;
        char b[32]; FormatNumber(r.gold * q, b, sizeof b);
        UiTextf(1380, y + 4, 24, player.gold >= r.gold * q ? COL_INK : COL_BAD, "Gold: %s", b);
        /* Mengenwahl: max  +10  [-1 Zahl +1]  -10  0 */
        double qy = 925;
        UiText(1380, qy - 28, 18, COL_MUTED, "Menge");
        if (UiButton(1380, qy, 72, 44, "max")) craftQty = maxQ;
        if (UiButton(1458, qy, 66, 44, "+10")) craftQty = q + 10 > 9999 ? 9999 : q + 10;
        if (UiButton(1532, qy, 40, 44, "-")) craftQty = q > 1 ? q - 1 : 0;
        char qb[16]; snprintf(qb, sizeof qb, "%d", q);
        UiFill(1574, qy, 76, 44, COL_PARCH_L); UiTextC(1612, qy + 8, 26, COL_INK, qb);
        if (UiButton(1652, qy, 40, 44, "+")) craftQty = q < 9999 ? q + 1 : q;
        if (UiButton(1700, qy, 66, 44, "-10")) craftQty = q > 10 ? q - 10 : 0;
        if (UiButton(1774, qy, 60, 44, "0")) craftQty = 0;
        int canQ = q >= 1 && q <= maxQ;
        snprintf(mn, sizeof mn, "%dx herstellen", q);
        if (UiButtonEx(1380, 990, 500, 56, q >= 1 ? mn : "Herstellen", canQ, 0xBFE3A8)) {
            int made = 0;
            for (int i = 0; i < q; i++) if (CraftRecipeDo(craftSel, craftClass)) made++; else break;
            if (made) Toast("%dx %s hergestellt", made, nm);
        }
        if (!stackOut && InvFreeSlots() == 0) UiText(1380, 1050, 16, COL_BAD, "Inventar voll");
    } else UiText(1380, 210, 22, COL_MUTED, "Eintrag anklicken");
}

/* ================================================================== */
/* Shop-Tab                                                           */
/* ================================================================== */


static int  shopSel[3];                       /* gewählter Reiter je Ebene (Index unter den Namen der Ebene) */
static UiScroll scOffers;

/* Reiter-Namen der Ebene lvl (unter dem Pfad der gewählten Reiter darüber) */
static int ShopLevelNames(int lvl, char names[][40], int max, const char sel[][40]) {
    int n = 0;
    for (int i = 0; i < ShopOfferCount; i++) {
        char parts[3][40] = {{0}}; int np = 0;
        const char *p = ShopOffers[i].path;
        while (*p && np < 3) {
            int l = 0; while (p[l] && p[l] != '/') l++;
            snprintf(parts[np], sizeof parts[np], "%.*s", l < 39 ? l : 39, p); np++;
            p += l; if (*p == '/') p++;
        }
        if (np <= lvl) continue;
        int match = 1;
        for (int k = 0; k < lvl; k++) if (strcmp(parts[k], sel[k])) match = 0;
        if (!match) continue;
        int dup = 0; for (int j = 0; j < n; j++) if (!strcmp(names[j], parts[lvl])) dup = 1;
        if (!dup && n < max) snprintf(names[n++], 40, "%s", parts[lvl]);
    }
    return n;
}
static const char *LimitLabel(const ShopOffer *o, char *b, int n) {
    static const char *W[] = { "", "Täglich", "Wöchentlich", "Monatlich", "pro Savegame" };
    if (o->limKind == SHOPLIM_NONE) snprintf(b, n, "kein Limit");
    else if (o->limKind == SHOPLIM_SAVEGAME) snprintf(b, n, "%dx pro Savegame", o->limN);
    else snprintf(b, n, "%dx %s", o->limN, W[o->limKind]);
    return b;
}

static int shopConfirm = -1;     /* Angebot (Index), dessen Kauf-Zusammenfassung offen ist; -1 = zu */

/* Vorschau-Item eines Angebots (leer bei Diamanten) */
static Item ShopShowItem(const ShopOffer *o) {
    Item show; memset(&show, 0, sizeof show);
    if (!strncmp(o->give, "random_stone", 12)) show = ItemMakeStack(CAT_STONE, 0, !strcmp(o->give, "random_stone_armor") ? STONE_ARMOR : !strcmp(o->give, "random_stone_jewelry") ? STONE_JEWELRY : STONE_WEAPON, 1);
    else if (!strcmp(o->give, "random_ring")) show = ItemMake(CAT_RING, 0, 0, 0);
    else if (!strcmp(o->give, "random_necklace")) show = ItemMake(CAT_NECKLACE, 0, 0, 0);
    else if (strcmp(o->give, "diamonds")) show = ShopMakeFromId(o->give, 1);
    return show;
}

/* Kauf-Zusammenfassung: großes Symbol, Beschreibung und ein Knopf mit dem Preis, der den Kauf abschließt */
static void ShopConfirmDialog(void) {
    if (shopConfirm < 0 || shopConfirm >= ShopOfferCount) { shopConfirm = -1; return; }
    const ShopOffer *o = &ShopOffers[shopConfirm];
    UiFillA(0, 78, 1920, 1002, 0x000000, 150);
    double w = 720, h = 640, x = (1920 - w) / 2, y = 200;
    UiPanel(x, y, w, h);
    UiPanelTitle(x, y, w, "Kauf");
    Item show = ShopShowItem(o);
    double is = 220, ix = x + (w - is) / 2, iy = y + 70;
    if (!ItemIsEmpty(&show)) UiItemIcon(ix, iy, is, &show);
    else if (!strcmp(o->give, "diamonds")) DrawImageScaled(UiIcon[IC_DIAMOND], (int)ix, (int)iy, (int)is, (int)is);
    char t[160]; snprintf(t, sizeof t, "%dx %s", o->amount, o->name);
    UiTextC(x + w / 2, iy + is + 24, 32, COL_INK, t);
    if (o->info[0]) UiTextC(x + w / 2, iy + is + 70, 20, COL_MUTED, o->info);
    char lb[40]; LimitLabel(o, lb, sizeof lb);
    int left = ShopOfferLeft(o);
    if (o->limKind != SHOPLIM_NONE) { UiTextf(x + 40, iy + is + 108, 20, left > 0 ? COL_INK : COL_BAD, "{%s}  noch %d", lb, left); }
    char cb[32]; FormatNumber((double)o->cost, cb, sizeof cb);
    char lab[64]; if (o->cost > 0) snprintf(lab, sizeof lab, "Kaufen für %s Diamanten", cb); else snprintf(lab, sizeof lab, "Abholen");
    if (UiButtonEx(x + 40, y + h - 160, w - 80, 70, lab, left != 0 && player.diamonds >= o->cost, 0xBFE3A8)) {
        char err[64];
        if (ShopBuyOffer(shopConfirm, err, sizeof err)) Toast("%dx %s", o->amount, o->name); else Toast("%s", err);
        shopConfirm = -1;
    }
    if (UiButtonEx(x + w / 2 - 110, y + h - 74, 220, 50, "Abbrechen", 1, 0xE8B0A8)) shopConfirm = -1;
}

static void ShopTab(void) {
    { static int hook = 0; if (!hook && getenv("SUPERPANOPTYCUS_SHOPCONFIRM")) { hook = 1; shopConfirm = atoi(getenv("SUPERPANOPTYCUS_SHOPCONFIRM")); } }   /* Test-Hook */
    uiBlock = shopConfirm >= 0;
    ShopCheckPeriods();
    /* Reiterzeilen */
    char names[3][12][40], sel[3][40] = {{0}};
    int cnt[3] = {0, 0, 0}, rows = 0;
    for (int l = 0; l < 3; l++) {
        cnt[l] = ShopLevelNames(l, names[l], 12, sel);
        if (cnt[l] == 0) break;
        if (shopSel[l] >= cnt[l] || shopSel[l] < 0) shopSel[l] = 0;
        snprintf(sel[l], sizeof sel[l], "%s", names[l][shopSel[l]]);
        double y = 96 + l * 36;
        for (int i = 0; i < cnt[l]; i++) {
            if (UiButtonEx(20 + i * 196, y, 190, 32, names[l][i], 1, i == shopSel[l] ? 0xFFE9CC : COL_PARCH_D)) {
                shopSel[l] = i;
                for (int k = l + 1; k < 3; k++) shopSel[k] = 0;
                scOffers.off = 0;
            }
        }
        rows++;
    }
    char b[48]; FormatNumber((double)player.diamonds, b, sizeof b);
    UiTextf(1560, 100, 26, COL_INK, "Diamanten: %s", b);
    FormatNumber(player.gold, b, sizeof b);
    UiTextf(1560, 136, 22, COL_MUTED, "Gold: %s", b);
    /* Angebote der gewählten Ebene */
    char full[128] = ""; int deep = rows;
    for (int l = 0; l < rows; l++) { if (l) strcat(full, "/"); strcat(full, sel[l]); }
    int list[MAX_OFFERS], n = 0;
    for (int i = 0; i < ShopOfferCount; i++) {
        const ShopOffer *o = &ShopOffers[i];
        size_t fl = strlen(full);
        if (strncmp(o->path, full, fl) != 0 || (o->path[fl] != 0 && o->path[fl] != '/')) continue;
        list[n++] = i;
    }
    (void)deep;
    UiPanel(20, 56 + rows * 36 + 52, 1880, 1056 - (56 + rows * 36 + 52));
    double top = 56 + rows * 36 + 52;
    UiPanelTitle(20, top, 1880, full[0] ? full : "Shop");
    double off = UiScrollBegin(&scOffers, 24, top + 46, 1872, 1056 - top - 56, n * 78 + 8);
    for (int k = 0; k < n; k++) {
        const ShopOffer *o = &ShopOffers[list[k]];
        double y = top + 56 + k * 78 - off;
        UiFill(34, y, 1840, 70, COL_PARCH_D);
        int left = ShopOfferLeft(o);
        Item show = ShopShowItem(o);
        if (!ItemIsEmpty(&show)) UiItemIcon(44, y + 6, 58, &show);
        else if (!strcmp(o->give, "diamonds")) DrawImageScaled(UiIcon[IC_DIAMOND], 44, y + 6, 58, 58);
        UiTextf(120, y + 6, 24, COL_INK, "%dx %s", o->amount, o->name);
        if (o->info[0]) UiText(120, y + 38, 18, COL_MUTED, o->info);
        char lb[40]; LimitLabel(o, lb, sizeof lb);
        if (o->limKind == SHOPLIM_NONE) UiTextf(1060, y + 24, 20, COL_INK, "{%s}", lb);
        else UiTextf(1060, y + 24, 20, left > 0 ? COL_INK : COL_BAD, "{%s}  noch %d", lb, left);
        char cb[32]; FormatNumber((double)o->cost, cb, sizeof cb);
        char lab[64]; if (o->cost > 0) snprintf(lab, sizeof lab, "Kaufen (%s Dia)", cb); else snprintf(lab, sizeof lab, "Abholen");
        if (UiButtonEx(1560, y + 12, 290, 46, lab, left != 0 && player.diamonds >= o->cost, 0xBFE3A8)) {
            shopConfirm = list[k];
        }
    }
    UiScrollEnd();
    if (n == 0) UiText(60, top + 70, 24, COL_MUTED, "Hier gibt es nichts.");
}

/* ================================================================== */
/* Karten-Tab                                                         */
/* ================================================================== */

#define MAP_GROUPS (StoryChapters + 2)

static void GroupStages(int g, int *first, int *count) {
    if (g < StoryChapters) { *first = g * StoryMapsPerChapter; *count = StoryMapsPerChapter; }
    else if (g == StoryChapters) { *first = StoryChapters * StoryMapsPerChapter; *count = TempleCount; }
    else { *first = StoryChapters * StoryMapsPerChapter + TempleCount; *count = RuinsCount; }
}

static void MapsTab(void) {
    if (mapHeroA < 0 || !heroes[mapHeroA].isHero) mapHeroA = heroes[selHero].isHero ? selHero : FirstHero();
    UiPanel(20, 96, 360, 960);
    UiPanelTitle(20, 96, 360, "Kapitel");
    double off = UiScrollBegin(&scChapters, 24, 142, 352, 908, MAP_GROUPS * 66 + 8);
    for (int g = 0; g < MAP_GROUPS; g++) {
        char b[64];
        if (g < StoryChapters) snprintf(b, sizeof b, "%d  %s", g + 1, ChapterNames[g]);
        else snprintf(b, sizeof b, g == StoryChapters ? "Tempel (zähe Gegner)" : "Ruinen (harte Gegner)");
        int first, cnt; GroupStages(g, &first, &cnt);
        int open = cnt > 0 && StageUnlocked(first);
        if (UiButtonEx(34, 150 + g * 66 - off, 332 - 18, 56, b, open, g == mapGroup ? 0xFFE9CC : (g >= StoryChapters ? 0xE8C8F0 : COL_PARCH_D))) { mapGroup = g; mapSel = -1; scStages.off = 0; }
    }
    UiScrollEnd();
    if (mapGroup >= MAP_GROUPS) mapGroup = 0;
    int first, cnt; GroupStages(mapGroup, &first, &cnt);
    UiPanel(400, 96, 900, 960);
    UiPanelTitle(400, 96, 900, mapGroup < StoryChapters ? ChapterNames[mapGroup] : (mapGroup == StoryChapters ? "Tempel" : "Ruinen"));
    off = UiScrollBegin(&scStages, 404, 142, 892, 908, cnt * 176 + 8);
    for (int i = 0; i < cnt; i++) {
        int s = first + i;
        const StageDef *S = &Stages[s];
        double y = 156 + i * 176 - off;
        int open = StageUnlocked(s), cleared = player.cleared[s], sel = (mapSel == s);
        UiFill(414, y - 3, 854, 166, COL_INK);
        UiFill(417, y, 848, 160, sel ? 0xFFE9CC : (open ? COL_PARCH_D : 0xBDB3A3));
        UiText(436, y + 6, 32, COL_INK, S->name);
        UiTextf(436, y + 48, 22, COL_INK, "Monster-Level %d   %s", S->level, StageKindName(S->kind));
        UiTextf(436, y + 78, 20, COL_MUTED, S->partyMax > 1 ? "Gruppen: bis zu 2 Helden" : "Nur 1 Held");
        UiText(436, y + 106, 20, cleared ? COL_GOOD : (open ? COL_INK : COL_BAD), cleared ? "Geschafft OK" : (open ? "Freigeschaltet" : "Gesperrt - Voraussetzung schaffen"));
        /* Helden, die gerade hier sind */
        double hy = y + 10;
        for (int h = 0; h < MAX_HEROES; h++) if (heroes[h].isHero && heroes[h].stage == s) {
            UiFill(1000, hy, 24, 24, CLASS_COLORS[heroes[h].class]); UiText(1030, hy, 18, COL_INK, heroes[h].name); hy += 28;
        }
        if (open && UiHover(417, y, 848, 160) && uiClick && !uiClickUsed) { mapSel = s; uiClickUsed = 1; }
    }
    UiScrollEnd();
    /* Heldenwahl + Start */
    UiPanel(1320, 96, 580, 960);
    UiPanelTitle(1320, 96, 580, "Helden schicken");
    int maxHeroes = mapSel >= 0 ? Stages[mapSel].partyMax : 1;
    UiTextf(1340, 150, 20, COL_MUTED, mapSel >= 0 ? "Wähle %s" : "Zuerst Karte wählen", maxHeroes > 1 ? "bis zu 2 Helden" : "1 Helden");
    int row = 0;
    off = UiScrollBegin(&scMapHeroes, 1324, 182, 572, 780, HeroCount() * 56 + 8);
    for (int h = 0; h < MAX_HEROES; h++) {
        if (!heroes[h].isHero) continue;
        double y = 184 + row * 56 - off;
        int chosen = (h == mapHeroA || h == mapHeroB);
        UiFill(1334, y, 534, 50, chosen ? 0xBFE3A8 : COL_PARCH_D);
        UiFill(1334, y, 8, 50, CLASS_COLORS[heroes[h].class]);
        UiTextf(1354, y + 4, 24, COL_INK, "%s  Lv %d", heroes[h].name, heroes[h].level);
        UiTextf(1354, y + 28, 16, COL_MUTED, "%s", heroes[h].stage >= 0 ? Stages[heroes[h].stage].name : "im Lager");
        if (UiHover(1334, y, 534, 50) && uiClick && !uiClickUsed) {
            uiClickUsed = 1;
            if (h == mapHeroA) { mapHeroA = mapHeroB; mapHeroB = -1; }
            else if (h == mapHeroB) mapHeroB = -1;
            else if (mapHeroA < 0) mapHeroA = h;
            else if (maxHeroes > 1 && mapHeroB < 0) mapHeroB = h;
            else mapHeroA = h;
        }
        row++;
    }
    UiScrollEnd();
    int canStart = mapSel >= 0 && mapHeroA >= 0 && StageUnlocked(mapSel) && (mapHeroB < 0 || maxHeroes > 1);
    if (UiButtonEx(1340, 980, 540, 56, "Auf die Karte schicken", canStart, 0xBFE3A8)) {
        int b = (maxHeroes > 1) ? mapHeroB : -1;
        if (StartStage(mapHeroA, mapSel, b)) { Toast("Los geht's: %s", Stages[mapSel].name); activeHero = mapHeroA; }
    }
}

/* ================================================================== */
/* Einstellungen-Tab                                                  */
/* ================================================================== */

static void SettingsTab(void) {
    static double snapshot[256]; static int haveSnap = 0;
    UiPanel(20, 96, 1880, 960);
    UiPanelTitle(20, 96, 1880, "Einstellungen");
    UiText(44, 146, 20, COL_MUTED, "Änderungen gelten sofort und werden in superpanoptycus.conf gespeichert. Weitere Werte (Balancing, Karten ...) stehen im Ordner data/.");
    int n = 0;
    for (int i = 0; i < cfgCount; i++) if (cfgDefs[i].ranged && (DebugMode() || strcmp(cfgDefs[i].name, "collision"))) n++;
    double off = UiScrollBegin(&scSettings, 24, 180, 1872, 860, n * 56 + 80);
    double y = 190 - off;
    for (int i = 0; i < cfgCount; i++) {
        CfgDef *d = &cfgDefs[i];
        if (!d->ranged) continue;
        if (!DebugMode() && !strcmp(d->name, "collision")) continue;
        if (!DebugMode() && (!strcmp(d->name, "render_distance") || !strcmp(d->name, "gamespeed") || !strcmp(d->name, "autosave_seconds"))) continue;
        char label[96]; snprintf(label, sizeof label, "%s", d->desc);
        char *p = strstr(label, " ("); if (p) *p = 0;
        double v = *d->val;
        if (d->userMin == 0 && d->userMax == 1) {
            int on = v != 0;
            if (UiCheck(60, y + 2, label, &on)) *d->val = on;
        } else {
            UiNumField(6000 + i, 60, y, 520, 220, label, T_DBL, d->val, d->userMin, d->userMax, d->userStep);
            UiTextf(1000, y + 8, 18, COL_MUTED, "erlaubt: %.10g bis %.10g", d->userMin, d->userMax);
            if (v < d->userMin || v > d->userMax) UiText(1380, y + 8, 18, COL_BAD, "außerhalb des Bereichs (aus superpanoptycus.conf übernommen)");
            if (!strcmp(d->name, "gamespeed") && v < 1) UiText(1380, y + 8, 18, COL_MUTED, "Zeitlupe");
            if (!strcmp(d->name, "max_fps") && v <= 0) UiText(1380, y + 8, 18, COL_MUTED, "unbegrenzt");
        }
        if (!strcmp(d->name, "render_height")) UiText(1380, y + 8, 18, COL_MUTED, "wirkt nach Neustart");
        y += 56;
    }
    UiScrollEnd();
    /* Änderungen erkennen und superpanoptycus.conf schreiben */
    int changed = !haveSnap;
    for (int i = 0; i < cfgCount && i < 256; i++) { if (snapshot[i] != *cfgDefs[i].val) changed = 1; }
    if (changed) {
        if (haveSnap && !uiFocus) CfgSave(PathConf());
        if (!uiFocus) { for (int i = 0; i < cfgCount && i < 256; i++) snapshot[i] = *cfgDefs[i].val; haveSnap = 1; }
    }
}

/* ================================================================== */
/* Offline-Tab: Offline-Punkte ausgeben                               */
/* ================================================================== */

/* großer Knopf mit Symbol, Titel, Zeilen und Preis; Rückgabe 1 bei Klick (nur wenn aktiv) */
static int OfflineBigButton(double x, double y, double w, double h, int icon, const char *title, const char *l1, const char *l2, double cost, int enabled) {
    int hov = UiHover(x, y, w, h);
    UiFill(x - 3, y - 3, w + 6, h + 6, COL_INK);
    UiFill(x, y, w, h, enabled ? (hov ? 0xD6F2C6 : 0xBFE3A8) : 0xB0A898);
    double is = 270;
    DrawImageScaled(UiIcon[icon], (int)(x + (w - is) / 2), (int)(y + 24), (int)is, (int)is);
    UiTextC(x + w / 2, y + 330, 25, COL_INK, title);
    UiTextC(x + w / 2, y + 380, 22, COL_INK, l1);
    UiTextC(x + w / 2, y + 416, 20, COL_MUTED, l2);
    char c[48]; snprintf(c, sizeof c, "%.0f Punkte", cost);
    UiTextC(x + w / 2, y + h - 66, 34, enabled ? COL_INK : COL_BAD, c);
    if (hov && uiClick && !uiClickUsed) { uiClickUsed = 1; return enabled; }
    return 0;
}

static void OfflineTab(void) {
    UiPanel(20, 96, 1880, 960);
    UiPanelTitle(20, 96, 1880, "Offline");
    double pts = floor(player.offPoints), mx = cfg.offline_points_max > 0 ? cfg.offline_points_max : 1;
    UiTextf(60, 152, 40, COL_INK, "Offline-Punkte: %.0f / %.0f", pts, cfg.offline_points_max);
    UiBar(60, 206, 1800, 26, pts >= mx ? 1 : pts / mx, 0x57C257);
    UiTextf(60, 246, 20, COL_MUTED, "Für jede Stunde, die das Spiel aus war, gibt es %.0f Punkte (höchstens für %.0f Stunden = %.0f Punkte je Abwesenheit, insgesamt höchstens %.0f).",
            cfg.offline_points_per_hour, cfg.offline_max_hours, cfg.offline_max_hours * cfg.offline_points_per_hour, cfg.offline_points_max);
    UiText(60, 274, 20, COL_MUTED, "Gib sie aus: eine Stunde Schriftrollen-Wirkung oder eine Stunde Fortschritt nachholen - wann und wofür du willst.");
    long long now = (long long)time(NULL);
    const double w = 350, h = 620, y = 330;
    for (int k = 0; k < 5; k++) {
        double x = 40 + k * 368;
        if (k < SCR_COUNT) {
            long long left = player.scrollUntil[k] > now ? player.scrollUntil[k] - now : 0;
            char l1[64], l2[64];
            snprintf(l1, sizeof l1, "1 Stunde aktivieren");
            if (left > 0) snprintf(l2, sizeof l2, "wirkt noch %lld:%02lld h", left / 3600, (left / 60) % 60); else snprintf(l2, sizeof l2, "derzeit nicht aktiv");
            if (OfflineBigButton(x, y, w, h, IC_SCROLL + k, ScrollName(k), l1, l2, cfg.offline_scroll_cost, pts >= cfg.offline_scroll_cost)) {
                long long base = player.scrollUntil[k] > now ? player.scrollUntil[k] : now;
                player.scrollUntil[k] = base + 3600;
                player.offPoints -= cfg.offline_scroll_cost;
                Toast("%s: 1 Stunde aktiviert", ScrollName(k));
            }
        } else {
            static int hoursSel = 0;                       /* 0 = 1 Stunde, 1 = 4 Stunden, 2 = 16 Stunden */
            static const int HOURS[3] = { 1, 4, 16 };
            static const char *HLAB[3] = { "1 Stunde", "4 Stunden", "16 Stunden" };
            for (int r = 0; r < 3; r++) {                  /* Klicks zuerst, damit der große Knopf sie nicht mitnimmt */
                double ry = y + h - 166 + r * 34;
                if (UiHover(x + 70, ry, w - 140, 32) && uiClick && !uiClickUsed) { uiClickUsed = 1; hoursSel = r; }
            }
            double cost = cfg.offline_points_per_hour * HOURS[hoursSel];
            char l1[48]; snprintf(l1, sizeof l1, "%d Stunden Fortschritt", HOURS[hoursSel]); if (HOURS[hoursSel] == 1) snprintf(l1, sizeof l1, "1 Stunde Fortschritt");
            int go = OfflineBigButton(x, y, w, h, IC_CLOCK, "Offline-Zeit nachholen", l1, "ohne Schriftrollen", cost, pts >= cost && cost > 0);
            for (int r = 0; r < 3; r++) {
                double ry = y + h - 166 + r * 34, rx = x + 70;
                UiFill(rx - 2, ry + 2, 30, 30, COL_INK); UiFill(rx, ry + 4, 26, 26, UiHover(x + 70, ry, w - 140, 32) ? COL_PARCH_L : COL_PARCH);
                if (r == hoursSel) UiFill(rx + 6, ry + 10, 14, 14, COL_INK);
                UiText(rx + 40, ry + 5, 22, COL_INK, HLAB[r]);
            }
            if (go) { player.offPoints -= cost; gOffPending = 3600.0 * HOURS[hoursSel]; }
        }
    }
}

/* ================================================================== */
/* Menü                                                               */
/* ================================================================== */

static void MenuScreen(void) {
    UiFill(0, 78, 1920, 1002, COL_BG);
    if (upOpen && upOpen < 3 && !UpgradeTarget()) upOpen = 0;
    switch (menuTab) {
    case TAB_HEROES: HeroesTab(); break;
    case TAB_INV:    InventoryTab(); break;
    case TAB_CRAFT:  CraftingTab(); break;
    case TAB_SHOP:   ShopTab(); break;
    case TAB_MAPS:   MapsTab(); break;
    case TAB_OFFLINE: OfflineTab(); break;
    case TAB_SETTINGS: SettingsTab(); break;
    }
    if (upOpen) { uiBlock = 0; if (upOpen == 3) MassDialog(); else if (upOpen == 4) AutoDisDialog(); else UpgradeDialog(); }
    if (menuTab != TAB_SHOP) shopConfirm = -1;
    else if (shopConfirm >= 0) { uiBlock = 0; ShopConfirmDialog(); }
}

/* ================================================================== */
/* Tastaturbedienung                                                  */
/* ================================================================== */

/* Reihenfolge für Tab / Shift+Tab: Vollbild, Raster, dann die Menü-Reiter */
static void CycleScreens(int dir) {
    int dbg = DebugMode() ? 1 : 0;   /* mit --debug zusätzlich der God-View-Reiter (Index 2) */
    int n = 2 + dbg + TAB_COUNT;
    int cur = (screen == SCR_HERO) ? 0 : (screen == SCR_GRID) ? 1 : (screen == SCR_GOD && dbg) ? 2 : 2 + dbg + menuTab;
    cur = ((cur + dir) % n + n) % n;
    if (cur == 0) { if (!heroes[activeHero].isHero) activeHero = FirstHero(); screen = SCR_HERO; }
    else if (cur == 1) screen = SCR_GRID;
    else if (dbg && cur == 2) screen = SCR_GOD;
    else { screen = SCR_MENU; menuTab = cur - 2 - dbg; }
    pickClass = 0;
}


static void KeysHeroesTab(int key) {
    if (!heroes[selHero].isHero) return;
    Hero *H = &heroes[selHero];
    if (key == KEY_UP || key == KEY_DOWN) {
        int dir = key == KEY_DOWN ? 1 : -1, k = selHero + dir;
        while (k >= 0 && k < MAX_HEROES && !heroes[k].isHero) k += dir;
        if (k >= 0 && k < MAX_HEROES) {
            selHero = k; selSlot = -1; confirmDismiss = 0;
            int row = 0; for (int h = 0; h < k; h++) if (heroes[h].isHero) row++;
            double top = row * 66, view = 808;
            if (top < scHeroes.off) scHeroes.off = top;
            if (top + 66 + 8 > scHeroes.off + view) scHeroes.off = top + 74 - view;
        }
    }
    if (key == 'a') { H->autopilotEnabled = !H->autopilotEnabled; H->manualTimer = 0; }
    if (key == 'n') H->autoNext = !H->autoNext;
    if (key == 'f') { int n; CollectChests(selHero, &n); Toast("Kisten von %s eingesammelt", H->name); }
    if (key == 'x') DismissStep();
}

static void KeysInventoryTab(int key) {
    if (key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT) {
        int d = key == KEY_UP ? -INV_COLS : key == KEY_DOWN ? INV_COLS : key == KEY_LEFT ? -1 : 1;
        if (selInv < 0) selInv = (key == KEY_RIGHT) ? 1 : (key == KEY_DOWN) ? INV_COLS : 0;
        else {
            int n = selInv + d;
            if (key == KEY_LEFT && selInv % INV_COLS == 0) n = selInv;
            if (key == KEY_RIGHT && selInv % INV_COLS == INV_COLS - 1) n = selInv;
            if (n >= 0 && n < MAX_INV) selInv = n;
        }
        return;
    }
    if (selInv < 0 || ItemIsEmpty(&player.inv[selInv])) { if (key == 'o') { InvSort(); selInv = -1; } return; }
    Item *it = &player.inv[selInv];
    if (key == 10 || key == 'e') {
        if (!heroes[selHero].isHero) return;
        const char *prob = HeroEquipProblem(selHero, it);
        if (prob) Toast("%s", prob); else { HeroEquip(selHero, selInv, -1); Toast("Angelegt"); }
    }
    /* z / s / S: zerlegen (zerlegbare Gegenstände sind nie stapelbar, Shift+S wirkt daher wie S); Markierung bleibt */
    if ((key == 'z' || key == 's' || key == 'S') && ItemDisassemble(it, &(DisassemblyResult){0})) { if (DisassembleItem(selInv)) Toast("Zerlegt"); else Toast("Nicht genug freie Inventarplätze"); }
    if (key == 'o') { InvSort(); selInv = -1; }
    if (key == 'v' && ItemStoneKind(it) >= 0) { upOpen = 2; upLast = 0; }
}


/* wird aus HandleKey aufgerufen; key ist 0, wenn ein Eingabefeld die Taste verbraucht hat */
static void ScreenKeys(int key) {
    if (pickClass) { if (key == 27) pickClass = 0; return; }
    if (!key) return;
    if (shopConfirm >= 0) { if (key == 27) shopConfirm = -1; return; }
    if (upOpen) { if (key == 27) upOpen = 0; return; }
    if (key == KEY_TAB) { CycleScreens(1); return; }
    if (key == KEY_BACKTAB) { CycleScreens(-1); return; }
    if (screen == SCR_GOD && DebugMode()) { GodKey(key); return; }
    if (screen != SCR_MENU) return;
    switch (menuTab) {
    case TAB_HEROES: KeysHeroesTab(key); break;
    case TAB_INV:    KeysInventoryTab(key); break;
    }
}

/* F1-Hilfe: alle Skill-Icons mit Name, Freischalt-Level und Beschreibung (solange F1 gehalten wird). */
static void UiTextWrapped(double x, double y, double w, double size, unsigned rgb, const char *s) {
    char line[512] = ""; int n = 0, ln = 0; const char *p = s;
    while (*p) {
        const char *e = p; while (*e && *e != ' ') e++;
        char word[96]; int wl = (int)(e - p); if (wl > 95) wl = 95; memcpy(word, p, wl); word[wl] = 0;
        char t[512]; snprintf(t, sizeof t, "%.400s%s%.95s", line, n ? " " : "", word);
        if (n && UiTextWidth(t, size) > w) { UiText(x, y + ln * (size + 2), size, rgb, line); ln++; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", t);
        n = 1; p = e; while (*p == ' ') p++;
    }
    if (n) UiText(x, y + ln * (size + 2), size, rgb, line);
}

static void DrawSkillHelp(int highlightClass) {
    UiPanel(20, 14, 1880, 1052);
    UiPanelTitle(20, 14, 1880, "Skill-Hilfe (F1 gedrückt halten)");
    double colW = 1880.0 / 4;
    for (int c = 0; c < CLASS_COUNT; c++) {
        double x0 = 36 + (c % 4) * colW, y0 = 70 + (c / 4) * 500;
        if (c == highlightClass) UiFill(x0 - 8, y0 - 6, colW - 8, 494, 0xF0E4B8);
        UiText(x0, y0, 26, COL_INK, ClassName(c));
        for (int i = 0; i < SKILLS_PER_CLASS; i++) {
            int id = SKILL_ID(c, i);
            const SkillDef *sk = &SkillDefs[id];
            double y = y0 + 34 + i * 76;
            UiFill(x0 - 2, y - 2, 68, 68, COL_INK);
            UiFill(x0, y, 64, 64, 0x20202C);
            DrawImageScaled(Tex_skillIcon[id], (int)x0 + 2, (int)y + 2, 60, 60);
            UiTextf(x0 + 74, y - 2, 18, COL_INK, "%s (Lv %d)", sk->name, sk->unlock);
            UiTextWrapped(x0 + 74, y + 20, colW - 100, 16, COL_MUTED, sk->desc);
        }
    }
}
