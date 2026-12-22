/* Prozedural erzeugte Grafiken (keine Bilddateien mehr).
 * Ein kleiner Software-Rasterizer mit Kantenglättung zeichnet in RGBA-Puffer,
 * aus denen Texturen entstehen. (wird von game.c eingebunden) */

#include "raster.h"

/* Entwicklungshilfe: SUPERPANOPTYCUS_GFXDUMP=<Ordner> schreibt jede erzeugte Grafik als .ppm (auf grauem Grund) */
static void GfxDump(const Gfx *g) {
    static int n = 0;
    const char *dir = getenv("SUPERPANOPTYCUS_GFXDUMP");
    if (!dir) return;
    char path[512]; snprintf(path, sizeof path, "%s/g%02d.ppm", dir, n++);
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", g->w, g->h);
    for (int i = 0; i < g->w * g->h; i++) {
        unsigned int p = g->px[i]; double a = ((p >> 24) & 255) / 255.0;
        unsigned char rgb[3] = { (unsigned char)(GFX_R(p) * a + 110 * (1 - a)), (unsigned char)(GFX_G(p) * a + 140 * (1 - a)), (unsigned char)(GFX_B(p) * a + 110 * (1 - a)) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}
static int GfxToImage(Gfx *g) { GfxDump(g); int id = CreateImageFromPixels(g->w, g->h, g->px); GfxFree(g); return id; }

/* ================================================================== */
/* Helden in Seitenansicht (256x256, Blick nach rechts; die Mitte der  */
/* Textur ist die Körpermitte, Füße bei y = 200). back = Rückenansicht */
/* beim Klettern.                                                      */
/* ================================================================== */

#define SKIN1 GC(255, 226, 196)
#define SKIN2 GC(222, 178, 140)

static void HeroSideBody(Gfx *g, int cls, int back) {
    static const unsigned int tunic[7][2] = {                                   /* hell, dunkel je Klasse */
        { GC(168, 180, 198), GC(96, 106, 124) }, { GC(100, 132, 236), GC(48, 62, 150) }, { GC(100, 186, 92), GC(48, 104, 46) },
        { GC(226, 132, 64), GC(140, 70, 30) }, { GC(92, 80, 118), GC(40, 34, 58) }, { GC(60, 188, 170), GC(24, 100, 92) }, { GC(255, 250, 236), GC(206, 194, 164) } };
    unsigned int t1 = tunic[cls % 7][0], t2 = tunic[cls % 7][1];
    /* Umhang */
    if (cls == CLASS_Mage || cls == CLASS_Assassin || cls == CLASS_Priest || cls == CLASS_Archer) {
        if (!back) { double c[8] = { 110, 116, 134, 116, 118, 184, 76, 178 }; GfxPoly(g, c, 4, t2, 1); }
    }
    GfxEllipseO(g, 128, 146, 30, 34, 4, t1, t2);                                /* Rumpf */
    GfxRRect(g, 100, 158, 156, 170, 4, GC(84, 58, 32), 1);                      /* Gürtel */
    GfxRRect(g, back ? 122 : 136, 157, back ? 134 : 150, 171, 2, GC(240, 200, 70), 1);
    if (back && (cls == CLASS_Mage || cls == CLASS_Assassin || cls == CLASS_Priest || cls == CLASS_Archer)) { double c[8] = { 104, 118, 152, 118, 164, 184, 92, 184 }; GfxPoly(g, c, 4, t2, 1); }
    if (back && cls == CLASS_Archer) { GfxLine(g, 108, 120, 146, 180, 14, GC(110, 74, 36)); for (int k = 0; k < 3; k++) GfxLine(g, 104 + k * 7, 122, 96 + k * 7, 98, 4, GC(230, 230, 230)); }

    const double hx = 130, hy = 88;                                             /* Kopf */
    if (cls == CLASS_Priest) { GfxRing(g, hx - 4, hy - 46, 30, 10, 6, GC(255, 214, 80), 0.9); }
    GfxEllipseO(g, hx, hy, 34, 33, 4, SKIN1, SKIN2);
    if (!back) {
        GfxEllipseO(g, hx + 18, hy - 2, 7, 6, 2.5, GC(255, 255, 255), GC(235, 235, 235)); GfxCircle(g, hx + 20, hy - 1, 3.4, GC(20, 20, 30), 1);
        GfxEllipseO(g, hx + 34, hy + 9, 6, 5, 2.5, SKIN1, SKIN2);               /* Nase */
        GfxLine(g, hx + 14, hy + 20, hx + 26, hy + 19, 3, GC(120, 70, 60));
        GfxEllipseO(g, hx - 8, hy + 6, 6, 9, 2.5, SKIN1, SKIN2);                /* Ohr */
    }
    switch (cls) {
    case CLASS_Knight:
        GfxEllipseO(g, hx - 2, hy - 8, 38, 36, 4, GC(176, 182, 194), GC(92, 98, 112));
        if (!back) { GfxRRect(g, hx + 6, hy - 10, hx + 36, hy + 2, 4, GC(14, 14, 20), 1); GfxCircle(g, hx + 22, hy - 4, 3, GC(255, 244, 200), 1); }
        GfxCapsule(g, hx + 6, hy - 44, hx - 40, hy - 20, 9, 5, GC(204, 44, 44), 1);
        break;
    case CLASS_Mage: {
        double hat[8] = { hx - 36, hy - 14, hx + 32, hy - 18, hx - 14, hy - 76, hx - 30, hy - 66 };
        GfxPoly(g, hat, 4, GC(88, 72, 190), 1);
        GfxEllipseO(g, hx - 2, hy - 15, 46, 11, 3, GC(126, 104, 226), GC(58, 44, 150));
        GfxLine(g, hx - 32, hy - 24, hx + 24, hy - 27, 7, GC(240, 200, 70));
        break; }
    case CLASS_Archer: {
        double hood[10] = { hx + 26, hy - 22, hx - 4, hy - 42, hx - 40, hy - 14, hx - 46, hy + 24, hx - 18, hy + 6 };
        GfxPoly(g, hood, 5, GC(94, 156, 74), 1);
        if (back) GfxEllipseO(g, hx, hy - 2, 37, 36, 4, GC(94, 156, 74), GC(46, 90, 44));
        GfxCapsule(g, hx - 6, hy - 38, hx - 36, hy - 58, 5, 2, GC(220, 60, 50), 1);
        break; }
    case CLASS_Warrior:
        GfxEllipseO(g, hx - 2, hy - 16, 37, 27, 4, GC(212, 150, 66), GC(120, 78, 30));
        GfxLine(g, hx - 36, hy - 14, hx + 33, hy - 14, 8, GC(200, 50, 40));
        { double horn[8] = { hx - 6, hy - 28, hx + 8, hy - 36, hx + 26, hy - 62, hx + 24, hy - 38 }; GfxPoly(g, horn, 4, GC(238, 230, 205), 1); }
        break;
    case CLASS_Assassin:
        GfxEllipseO(g, hx - 6, hy - 8, 39, 36, 4, GC(58, 58, 74), GC(20, 20, 30));
        if (!back) { GfxRRect(g, hx + 2, hy - 10, hx + 33, hy + 5, 6, SKIN1, 1); GfxCircle(g, hx + 20, hy - 3, 4, GC(200, 20, 30), 1); GfxRRect(g, hx - 2, hy + 8, hx + 34, hy + 26, 8, GC(36, 36, 48), 1); }
        GfxCapsule(g, hx - 24, hy + 26, hx - 52, hy + 44, 8, 3, GC(150, 30, 40), 1);
        break;
    case CLASS_Shaman: {
        static const unsigned int col[3] = { GC(40, 190, 170), GC(235, 90, 60), GC(250, 210, 70) };
        for (int k = 0; k < 6; k++) { double a = 3.14159 * (1.55 - 0.13 * k); GfxLeaf(g, hx - 4, hy - 20, hx - 4 + cos(a) * 62, hy - 20 + sin(a) * 52, 18, col[k % 3], GC(20, 40, 40)); }
        GfxLine(g, hx - 32, hy - 18, hx + 32, hy - 18, 9, GC(240, 232, 210));
        if (!back) { GfxLine(g, hx + 8, hy + 8, hx + 24, hy + 6, 3.5, GC(250, 250, 250)); }
        break; }
    case CLASS_Priest:
    default:
        GfxEllipseO(g, hx - 6, hy - 18, 35, 24, 4, GC(255, 252, 240), GC(214, 208, 190));
        GfxRRect(g, hx - 10, hy - 38, hx - 2, hy - 8, 2, GC(240, 190, 60), 1); GfxRRect(g, hx - 18, hy - 28, hx + 6, hy - 20, 2, GC(240, 190, 60), 1);
        break;
    }
}

/* Bein (128x128, Drehpunkt in der Mitte, hängt nach unten) */
static int GenLeg(void) {
    Gfx g = GfxNew(128, 128);
    GfxCapsule(&g, 64, 64, 64, 100, 12, 10, 0, 1); GfxCapsule(&g, 64, 64, 64, 100, 9, 7, GC(96, 84, 74), 1);
    GfxRRect(&g, 52, 96, 84, 110, 6, 0, 1); GfxRRect(&g, 55, 99, 81, 107, 4, GC(122, 82, 44), 1);
    return GfxToImage(&g);
}

/* links = gespiegelt */
static int GenHeroSide(int cls, int back, int mirror) {
    Gfx g = GfxNew(256, 256);
    HeroSideBody(&g, cls, back);
    if (mirror) for (int y = 0; y < 256; y++) for (int x = 0; x < 128; x++) { unsigned int t = g.px[y * 256 + x]; g.px[y * 256 + x] = g.px[y * 256 + 255 - x]; g.px[y * 256 + 255 - x] = t; }
    return GfxToImage(&g);
}

/* Kiste (128x128, Boden bei y = 112), je Stufe eingefärbter Beschlag */
static int GenChest(unsigned int trim) {
    Gfx g = GfxNew(128, 128);
    GfxRRect(&g, 18, 50, 110, 112, 8, 0, 1); GfxRRect(&g, 22, 70, 106, 108, 4, GC(150, 94, 44), 1);
    GfxRRect(&g, 22, 54, 106, 68, 8, GC(182, 122, 60), 1);
    GfxLine(&g, 24, 70, 104, 70, 6, trim);
    for (int s = -1; s <= 1; s += 2) GfxLine(&g, 64 + s * 30, 56, 64 + s * 30, 106, 7, trim);
    GfxRRect(&g, 55, 64, 73, 86, 4, 0, 1); GfxRRect(&g, 58, 67, 70, 83, 3, trim, 1); GfxCircle(&g, 64, 73, 3, 0, 1);
    return GfxToImage(&g);
}

/* ================================================================== */
/* weitere Sprites                                                     */
/* ================================================================== */

static int GenHand(int mirror) {
    Gfx g = GfxNew(64, 64);
    double cx = mirror ? 33 : 32, s = mirror ? -1 : 1;
    GfxEllipseO(&g, cx, 33, 15, 13, 3, GC(255, 255, 255), GC(236, 230, 226));
    for (int k = 0; k < 4; k++) {                                                                           /* Finger */
        double fx = cx + s * (-12 + k * 7.5);
        GfxCapsule(&g, fx, 22, fx + s * (k - 1.5) * 0.8, 16 + (k == 0 || k == 3 ? 2 : 0), 3.9, 3.9, 0, 1);
        GfxCapsule(&g, fx, 22, fx + s * (k - 1.5) * 0.8, 16 + (k == 0 || k == 3 ? 2 : 0), 2.4, 2.4, GC(255, 255, 255), 1);
    }
    GfxEllipse(&g, cx, 33, 13, 11, GC(255, 255, 255), 1);
    GfxLine(&g, cx - 10, 26, cx + 10, 26, 1.6, GC(120, 110, 105));
    return GfxToImage(&g);
}

static int GenWing(int right) {
    Gfx g = GfxNew(512, 512);
    unsigned int edge = GC(70, 70, 80), w1 = GC(255, 255, 255), w2 = GC(226, 228, 238);
    double bx = 236, by = 292;
    for (int row = 0; row < 2; row++)
        for (int i = 0; i < 7; i++) {
            double a = (108 + i * 10.7) * 3.14159265 / 180.0, l = row == 0 ? 205 + (i % 2) * 14 : 120 + (i % 3) * 6;
            if (row == 1) a = (100 + i * 11.5) * 3.14159265 / 180.0;
            GfxLeaf(&g, bx, by, bx + cos(a) * l, by + sin(a) * l, row == 0 ? 54 : 40, row == 0 ? w2 : w1, edge);
            GfxLine(&g, bx, by, bx + cos(a) * l * 0.92, by + sin(a) * l * 0.92, 2.2, GC(190, 192, 205));
        }
    GfxCircle(&g, bx, by, 14, GC(255, 255, 255), 1);
    if (right) for (int y = 0; y < 512; y++) for (int x = 0; x < 256; x++) { unsigned int t = g.px[y * 512 + x]; g.px[y * 512 + x] = g.px[y * 512 + 511 - x]; g.px[y * 512 + 511 - x] = t; }
    return GfxToImage(&g);
}

static int GenArrow(void) {
    Gfx g = GfxNew(512, 512);
    GfxLine(&g, 255, 258, 255, 378, 3.2, GC(40, 40, 46));
    double tip[6] = { 255, 246, 249, 262, 261, 262 };
    GfxPoly(&g, tip, 3, GC(120, 124, 132), 1);
    for (int k = 0; k < 3; k++) { double y = 354 + k * 9; GfxLine(&g, 255, y, 248, y + 9, 2.2, GC(30, 30, 36)); GfxLine(&g, 255, y, 262, y + 9, 2.2, GC(30, 30, 36)); }
    return GfxToImage(&g);
}
static int GenArcArrow(void) {
    Gfx g = GfxNew(512, 512);
    GfxCapsule(&g, 256, 255, 256, 278, 4, 1.5, GC(0, 255, 255), 1);
    GfxCapsule(&g, 256, 255, 256, 278, 2, 0.7, GC(210, 255, 255), 1);
    return GfxToImage(&g);
}
static int GenTarget(void) {
    Gfx g = GfxNew(32, 32);
    GfxRing(&g, 16, 16, 14, 14, 2.4, GC(255, 0, 0), 1);
    return GfxToImage(&g);
}

static void Chevrons(Gfx *g, unsigned int c) {
    for (int k = 0; k < 2; k++) {
        double ox = 28 + k * 100;
        double p[12] = { ox, 28, ox + 36, 28, ox + 100, 128, ox + 36, 228, ox, 228, ox + 64, 128 };
        GfxPoly(g, p, 6, c, 1);
    }
}
static int GenAutopilot(int on) {
    Gfx g = GfxNew(256, 256);
    GfxFill(&g, on ? GC(255, 128, 0) : GC(94, 47, 0), 255);
    Chevrons(&g, on ? GC(192, 192, 192) : GC(60, 60, 60));
    return GfxToImage(&g);
}
static int GenTiled(int full) {
    Gfx g = GfxNew(256, 256);
    GfxFill(&g, GC(255, 185, 152), 255);
    unsigned int c = GC(192, 192, 192);
    if (!full) { GfxRRect(&g, 14, 14, 122, 122, 2, c, 1); GfxRRect(&g, 134, 14, 242, 122, 2, c, 1); GfxRRect(&g, 14, 134, 122, 242, 2, c, 1); GfxRRect(&g, 134, 134, 242, 242, 2, c, 1); }
    else for (int sx = 0; sx < 2; sx++) for (int sy = 0; sy < 2; sy++) {
        double x = sx ? 242 : 14, y = sy ? 242 : 14, dx = sx ? -1 : 1, dy = sy ? -1 : 1;
        GfxLine(&g, x, y, x + dx * 80, y, 14, c); GfxLine(&g, x, y, x, y + dy * 80, 14, c);
    }
    return GfxToImage(&g);
}

/* Fertigkeiten-Symbole: weißer Grund, schwarze Zeichnung */
static int GenSkill(int kind) {
    Gfx g = GfxNew(256, 256);
    switch (kind) {
    case 0: /* Fächer (5) */
        GfxFill(&g, GC(255, 255, 255), 255);
        for (int k = 0; k < 5; k++) { double a = -2.0 + k * 0.5 + 0.0; GfxCapsule(&g, 128, 200, 128 + sin(a * 0.9 + 0.1) * 100, 200 - cos(a * 0.9 + 0.1) * 160, 6, 4, GC(0, 0, 0), 1); }
        GfxCircle(&g, 128, 200, 26, GC(0, 0, 0), 1);
        break;
    case 1: /* Kreis */
        GfxFill(&g, GC(255, 255, 255), 255);
        GfxRing(&g, 128, 128, 90, 92, 14, GC(0, 0, 0), 1);
        break;
    case 2: /* Spray: Punktewolke */
        GfxFill(&g, GC(255, 255, 255), 255);
        for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) {
            double d = hypot(x - 100, y - 128) / 110.0; if (d > 1) continue;
            if (GfxRnd(x, y) < pow(1 - d, 1.6) * 0.9) g.px[y * 256 + x] = GC(0, 0, 0) | 0xFF000000u;
        }
        break;
    default: /* Schrotflinte */
        GfxFill(&g, GC(255, 255, 255), 255);
        GfxRRect(&g, 24, 94, 160, 104, 2, GC(0, 0, 0), 1); GfxRRect(&g, 26, 96, 158, 102, 1, GC(255, 255, 255), 1);
        GfxRRect(&g, 24, 106, 160, 116, 2, GC(0, 0, 0), 1); GfxRRect(&g, 26, 108, 158, 114, 1, GC(255, 255, 255), 1);
        double st[14] = { 158, 94, 190, 96, 224, 118, 238, 140, 222, 142, 190, 124, 158, 120 };
        GfxPoly(&g, st, 7, GC(0, 0, 0), 1);
        break;
    }
    return GfxToImage(&g);
}

/* Teufelsgesicht des Standard-Monsters */
static int GenHumanMonster(void) {
    Gfx g = GfxNew(128, 128);
    for (int s = -1; s <= 1; s += 2) {
        double h[6] = { 64 + s * 40, 30, 64 + s * 62, 4, 64 + s * 52, 44 };
        GfxPoly(&g, h, 3, 0, 1);
        double h2[6] = { 64 + s * 41, 32, 64 + s * 58, 11, 64 + s * 51, 42 };
        GfxPoly(&g, h2, 3, GC(255, 255, 255), 1);
    }
    GfxEllipseO(&g, 64, 66, 54, 52, 4, GC(255, 255, 255), GC(238, 238, 244));
    for (int s = -1; s <= 1; s += 2) { GfxEllipseO(&g, 64 + s * 27, 54, 14, 7, 2, GC(255, 0, 0), GC(200, 0, 0)); }
    GfxLine(&g, 30, 96, 98, 96, 4, 0); GfxLine(&g, 40, 96, 42, 112, 4, 0); GfxLine(&g, 88, 96, 86, 112, 4, 0);
    GfxLine(&g, 41, 98, 41, 108, 2, GC(255, 255, 255)); GfxLine(&g, 87, 98, 87, 108, 2, GC(255, 255, 255));
    return GfxToImage(&g);
}

/* Dunkle Vignette für die Heldenansicht (1920x1080, in halber Auflösung erzeugt und gestreckt) */
static int GenHeroBG(void) {
    Gfx g = GfxNew(480, 270);
    for (int y = 0; y < 270; y++) for (int x = 0; x < 480; x++) {
        double dx = (x - 240) / 240.0, dy = (y - 135) / 135.0, d = sqrt(dx * dx + dy * dy) / 1.2; if (d > 1) d = 1;
        double t = d * d;
        g.px[y * 480 + x] = GC((int)(4 + 47 * t), (int)(3 + 35 * t), (int)(1 + 26 * t)) | 0xFF000000u;
    }
    return GfxToImage(&g);
}

/* Glimmer-Textur (weiche Scheibe), bisher in render.c */

/* Schrift-Atlas entpacken */
static int GenFontAtlas(void) {
    #include "font_atlas.inc"
    Gfx g = GfxNew(UIFONT_ATLAS_W, UIFONT_ATLAS_H);
    size_t total = (size_t)UIFONT_ATLAS_W * UIFONT_ATLAS_H, pos = 0;
    for (size_t i = 0; i + 1 < sizeof UiFontAtlasRle && pos < total; i += 2)
        for (int k = 0; k < UiFontAtlasRle[i + 1] && pos < total; k++) g.px[pos++] = 0x00FFFFFFu | ((unsigned int)UiFontAtlasRle[i] << 24);
    return GfxToImage(&g);
}
