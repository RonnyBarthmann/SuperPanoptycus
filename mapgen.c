/* Kartengenerator: Sidescroller-Karten aus Kacheln (Layouts) und Chunk-Grafik/-Kollision. Chunk-Verwaltung: siehe unten. */
#include <SDL.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "raster.h"
#include "mapgen.h"

#define PI 3.14159265358979

/* ================================================================== */
/* Zufall und Rauschen                                                */
/* ================================================================== */

typedef struct { unsigned s; } Rng;
static unsigned RngNext(Rng *r) { unsigned x = r->s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; r->s = x ? x : 0x9E3779B9u; return r->s; }
static double Rng01(Rng *r) { return (RngNext(r) & 0xFFFFFF) / 16777216.0; }
static int RngInt(Rng *r, int n) { return n > 0 ? (int)(RngNext(r) % (unsigned)n) : 0; }
static void RngSeed(Rng *r, unsigned a, unsigned b, unsigned c) { r->s = GfxHash(GfxHash(a, b), c) | 1u; for (int i = 0; i < 3; i++) RngNext(r); }

static double Smooth(double t) { return t * t * (3 - 2 * t); }
/* Wertrauschen 0..1, stetig über die ganze Welt */
static double VNoise(double x, double y, unsigned seed) {
    double fx = floor(x), fy = floor(y);
    int ix = (int)fx, iy = (int)fy;
    double tx = Smooth(x - fx), ty = Smooth(y - fy);
    double a = GfxRnd(ix + seed * 7919u, iy), b = GfxRnd(ix + 1 + seed * 7919u, iy);
    double c = GfxRnd(ix + seed * 7919u, iy + 1), d = GfxRnd(ix + 1 + seed * 7919u, iy + 1);
    return (a + (b - a) * tx) * (1 - ty) + (c + (d - c) * tx) * ty;
}
static double Fbm(double x, double y, unsigned seed) {
    return VNoise(x, y, seed) * 0.5 + VNoise(x * 2.03, y * 2.03, seed + 1) * 0.3 + VNoise(x * 4.1, y * 4.1, seed + 2) * 0.2;
}

/* Zellmuster (Pflaster): liefert Zell-ID, Abstand zum Zellkern (f1) und zum zweitnächsten (f2) */
static void Cells(double x, double y, double cell, unsigned seed, unsigned *id, double *f1, double *f2) {
    double gx = x / cell, gy = y / cell;
    int ix = (int)floor(gx), iy = (int)floor(gy);
    double b1 = 1e9, b2 = 1e9; unsigned bid = 0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int cx = ix + i, cy = iy + j;
        unsigned h = GfxHash(cx + seed * 31u, cy * 17 + (int)seed);
        double px = cx + 0.15 + (h & 1023) / 1023.0 * 0.7, py = cy + 0.15 + ((h >> 10) & 1023) / 1023.0 * 0.7;
        double dx = px - gx, dy = py - gy, d = sqrt(dx * dx + dy * dy);
        if (d < b1) { b2 = b1; b1 = d; bid = h; } else if (d < b2) b2 = d;
    }
    *id = bid; *f1 = b1 * cell; *f2 = b2 * cell;
}

/* ================================================================== */
/* Layout: Sidescroller-Karte aus Kacheln (Tiles)                     */
/*                                                                    */
/* Die Karte ist in Räume (Zellen) zu CW x CH Kacheln eingeteilt. Die */
/* unterste Kachelreihe eines Raums ist sein Boden, so entstehen      */
/* Etagen. Räume werden waagerecht durch Durchgänge und senkrecht     */
/* durch Leitern und Seile verbunden: ein Hauptweg von links nach     */
/* rechts (Boss am Ende), davon Abzweige, dazu hohe Hallen und        */
/* Geheimräume hinter Scheinwänden.                                   */
/* ================================================================== */

#define CH 6                            /* Raumhöhe in Kacheln (5 Luft + 1 Boden) */

/* Raumarten (Spalte/Zeile im Raumraster) */
enum { RM_EMPTY = 0, RM_PATH, RM_HALLTOP, RM_SECRET };

struct MapLayout {
    LayoutConf conf;
    int    tw, th;                      /* Kachelraster */
    unsigned char *tile;                /* MT_* */
    int    cw, cols, rows, ox, oy;      /* Raumraster: Breite, Anzahl, Lage des ersten Raums */
    unsigned char *room, *outdoor;      /* je Raum: RM_*, offen zum Himmel */
    int   *roomNode;                    /* je Raum: Knoten des Wegbaums oder -1 */
    int    nNode;  double *nx, *ny; int *parent, *kind, *cell;   /* kind: 0 Hauptweg, 1 Abzweig */
    int    boss;
    double startX, startY, startDx, startDy;
    int    nWay;   double *way;
    int    nSpawn; MgSpawn *spawn;
    int    nChest; MgChest *chest;
    double pathLen;
};

static int TileGet(const MapLayout *L, int tx, int ty) { return tx < 0 || ty < 0 || tx >= L->tw || ty >= L->th ? MT_SOLID : L->tile[(size_t)ty * L->tw + tx]; }
static void TileSet(MapLayout *L, int tx, int ty, int v) { if (tx > 0 && ty > 0 && tx < L->tw - 1 && ty < L->th - 1) L->tile[(size_t)ty * L->tw + tx] = (unsigned char)v; }
static int RoomX(const MapLayout *L, int i) { return L->ox + i * L->cw; }
static int RoomY(const MapLayout *L, int j) { return L->oy + j * CH; }
static int Supports(int t) { return t == MT_SOLID || t == MT_PLATFORM || t == MT_LADDER || t == MT_ROPE; }

/* Kachel, auf der eine Figur stehen kann (Luft für Körper und Kopf, darunter Halt) */
static int Standable(const MapLayout *L, int tx, int ty) {
    int a = TileGet(L, tx, ty), h = TileGet(L, tx, ty - 1);
    return a != MT_SOLID && h != MT_SOLID && a != MT_LADDER && a != MT_ROPE && Supports(TileGet(L, tx, ty + 1));
}

static void Carve(MapLayout *L, int x0, int y0, int x1, int y1, int v) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) TileSet(L, x, y, v);
}

/* Spalte im Raum frei von Schächten (Abstand mindestens 1)? */
static int ShaftNear(const MapLayout *L, int tx, int y0, int y1) {
    for (int y = y0; y <= y1; y++) for (int x = tx - 1; x <= tx + 1; x++) { int t = TileGet(L, x, y); if (t == MT_LADDER || t == MT_ROPE) return 1; }
    return 0;
}

/* Leiter/Seil zwischen Raum (i, j) und dem Raum darunter */
static void AddShaft(MapLayout *L, Rng *r, int i, int j) {
    int x0 = RoomX(L, i), top = RoomY(L, j) + CH - 1, bot = RoomY(L, j + 1) + CH - 2;
    int x = x0 + 2;
    for (int k = 0; k < 40; k++) {
        x = x0 + 2 + RngInt(r, L->cw - 4);
        if (!ShaftNear(L, x, top - CH, bot + 1)) break;
    }
    int type = RngInt(r, 3) == 0 ? MT_ROPE : MT_LADDER;
    for (int y = top; y <= bot; y++) TileSet(L, x, y, type);
}

static void CarveDoor(MapLayout *L, int i, int j, int v) {          /* Durchgang zwischen Raum i und i+1 */
    int x = RoomX(L, i + 1), y = RoomY(L, j);
    Carve(L, x - 1, y + (v == MT_SECRET ? 2 : 1), x, y + CH - 2, v);
}

static void AddSpawn(MapLayout *L, double x, double y, int role) {
    if (L->nSpawn >= MAPGEN_MAX_SPAWN) return;
    L->spawn[L->nSpawn].x = x; L->spawn[L->nSpawn].y = y; L->spawn[L->nSpawn].role = role; L->nSpawn++;
}

/* zufällige Stehfläche in einem Raum (bei Hallen auch im oberen Teil); 0 = keine gefunden */
static int RandomStand(const MapLayout *L, Rng *r, int i, int j, int *tx, int *ty) {
    int tall = j > 0 && L->room[(j - 1) * L->cols + i] == RM_HALLTOP;
    for (int k = 0; k < 30; k++) {
        int x = RoomX(L, i) + 1 + RngInt(r, L->cw - 2);
        int y = RoomY(L, j) + CH - 2 - (RngInt(r, 3) == 0 ? 1 + RngInt(r, tall ? CH + 1 : 3) : 0);
        while (y < RoomY(L, j) + CH - 2 && !Standable(L, x, y)) y++;
        if (!Standable(L, x, y)) continue;
        *tx = x; *ty = y; return 1;
    }
    return 0;
}

static void AddChestSpot(MapLayout *L, int tx, int ty, int rank) {
    if (L->nChest >= MAPGEN_MAX_CHESTSPOT) return;
    L->chest[L->nChest].x = (tx + 0.5) * MG_TILE; L->chest[L->nChest].y = (ty + 1) * MG_TILE; L->chest[L->nChest].rank = rank; L->nChest++;
}

MapLayout *MapgenBuildLayout(const LayoutConf *conf) {
    if (conf->width < 4096 || conf->height < 2048 || conf->spacing < 512) return NULL;
    MapLayout *L = (MapLayout *)calloc(1, sizeof *L);
    L->conf = *conf;
    L->chest = (MgChest *)malloc(sizeof(MgChest) * MAPGEN_MAX_CHESTSPOT);
    L->tw = conf->width / MG_TILE; L->th = conf->height / MG_TILE;
    L->tile = (unsigned char *)calloc((size_t)L->tw * L->th, 1);     /* alles Fels */
    L->cw = conf->spacing / MG_TILE; if (L->cw < 8) L->cw = 8;
    L->cols = (L->tw - 2) / L->cw; L->rows = (L->th - 3) / CH;
    if (L->cols < 3 || L->rows < 2) { free(L->chest); free(L->tile); free(L); return NULL; }
    L->ox = (L->tw - L->cols * L->cw) / 2; L->oy = L->th - 1 - L->rows * CH;
    const int cols = L->cols, rows = L->rows, nr = cols * rows;
    L->room = (unsigned char *)calloc(nr, 1); L->outdoor = (unsigned char *)calloc(nr, 1);
    L->roomNode = (int *)malloc(sizeof(int) * nr);
    for (int i = 0; i < nr; i++) L->roomNode[i] = -1;
    L->nx = (double *)calloc(nr + 1, sizeof(double)); L->ny = (double *)calloc(nr + 1, sizeof(double));
    L->parent = (int *)calloc(nr + 1, sizeof(int)); L->kind = (int *)calloc(nr + 1, sizeof(int)); L->cell = (int *)calloc(nr + 1, sizeof(int));
    Rng rng; RngSeed(&rng, conf->seed, 0xA11CE, 1);
    static const int DI[4] = { 1, -1, 0, 0 }, DJ[4] = { 0, 0, 1, -1 };

    /* ---- Hauptweg: von links nach rechts, mit Auf- und Abstiegen, ohne Selbstberührung ---- */
    int *path = (int *)malloc(sizeof(int) * (nr + 1)), *dead = (int *)calloc(nr, sizeof(int));
    int plen = 0, want = conf->spineNodes > cols + 2 ? conf->spineNodes : cols + 2, ok = 0;
    for (int attempt = 0; attempt < 30 && !ok; attempt++) {
        memset(dead, 0, sizeof(int) * nr);
        int ci = 0, cj = conf->style == MAPSTYLE_FIELD ? 0 : RngInt(&rng, rows);
        plen = 0; path[plen++] = cj * cols; dead[cj * cols] = 1;
        for (int guard = 0; guard < 400000; guard++) {
            if (ci == cols - 1 && (plen >= want * 7 / 10 || attempt > 20)) { ok = 1; break; }
            double w[4], tot = 0;
            int more = plen + (cols - 1 - ci) < want;
            for (int d = 0; d < 4; d++) {
                int ni = ci + DI[d], nj = cj + DJ[d];
                w[d] = 0;
                if (ni < 0 || nj < 0 || ni >= cols || nj >= rows || dead[nj * cols + ni]) continue;
                w[d] = d == 0 ? (more ? 1.6 : 4.0) : d == 1 ? (more ? 0.5 : 0.15) : (more ? 1.5 : 0.6);
                tot += w[d];
            }
            if (tot <= 0) {                                          /* Sackgasse: zurück */
                if (plen <= 1) break;
                plen--; ci = path[plen - 1] % cols; cj = path[plen - 1] / cols;
                continue;
            }
            double pick = Rng01(&rng) * tot; int d = 0;
            for (; d < 3; d++) { if (pick < w[d]) break; pick -= w[d]; }
            ci += DI[d]; cj += DJ[d]; path[plen++] = cj * cols + ci; dead[cj * cols + ci] = 1;
        }
    }
    if (!ok) {                                                       /* Notlösung: gerade Linie */
        plen = 0; for (int i = 0; i < cols; i++) path[plen++] = i;
    }
    for (int k = 0; k < plen; k++) {
        int n = L->nNode++;
        L->cell[n] = path[k]; L->parent[n] = n - 1; L->kind[n] = 0; L->room[path[k]] = RM_PATH; L->roomNode[path[k]] = n;
    }
    L->boss = plen - 1;

    /* ---- Abzweige ---- */
    for (int b = 0, guard = 0; b < conf->branches && guard < conf->branches * 40; guard++) {
        int from = 1 + RngInt(&rng, L->nNode - 1);
        if (from >= L->nNode || from == L->boss) continue;
        int ci = L->cell[from] % cols, cj = L->cell[from] / cols;
        int len = conf->branchMin + RngInt(&rng, conf->branchMax - conf->branchMin + 1);
        int prev = from, made = 0;
        for (int s = 0; s < len; s++) {
            int tries[8], nt = 0;
            for (int d = 0; d < 4; d++) {
                int ni = ci + DI[d], nj = cj + DJ[d];
                if (ni < 0 || nj < 0 || ni >= cols || nj >= rows || L->room[nj * cols + ni] != RM_EMPTY) continue;
                tries[nt++] = d; if (d < 2) tries[nt++] = d;          /* waagerecht häufiger */
            }
            if (!nt) break;
            int d = tries[RngInt(&rng, nt)];
            ci += DI[d]; cj += DJ[d];
            int n = L->nNode++, c = cj * cols + ci;
            L->cell[n] = c; L->parent[n] = prev; L->kind[n] = 1; L->room[c] = RM_PATH; L->roomNode[c] = n; prev = n; made++;
        }
        if (made) b++;
    }

    /* ---- Räume ausheben ---- */
    for (int c = 0; c < nr; c++) if (L->room[c] == RM_PATH) {
        int x = RoomX(L, c % cols), y = RoomY(L, c / cols);
        Carve(L, x + 1, y, x + L->cw - 2, y + CH - 2, MT_AIR);
        if (conf->style != MAPSTYLE_TEMPLE && c / cols == 0) {       /* oberste Etage: unter freiem Himmel */
            L->outdoor[c] = 1;
            Carve(L, x + 1, 1, x + L->cw - 2, y, MT_AIR);
        }
    }
    int *childCount = (int *)calloc(L->nNode, sizeof(int));
    for (int n = 1; n < L->nNode; n++) {
        int a = L->cell[L->parent[n]], b = L->cell[n];
        childCount[L->parent[n]]++;
        int ai = a % cols, aj = a / cols, bi = b % cols, bj = b / cols;
        if (aj == bj) {
            CarveDoor(L, ai < bi ? ai : bi, aj, MT_AIR);
            if (L->outdoor[a] && L->outdoor[b]) Carve(L, RoomX(L, (ai < bi ? ai : bi) + 1) - 1, 1, RoomX(L, (ai < bi ? ai : bi) + 1), RoomY(L, 0) + CH - 2, MT_AIR);
        }
    }
    for (int n = 1; n < L->nNode; n++) {
        int a = L->cell[L->parent[n]], b = L->cell[n];
        if (a % cols == b % cols) AddShaft(L, &rng, a % cols, a / cols < b / cols ? a / cols : b / cols);
    }

    /* ---- hohe Hallen: freier Raum darüber wird mit ausgehoben, oben eine Galerie ---- */
    for (int p = 0, guard = 0; p < conf->plazas && guard < conf->plazas * 60; guard++) {
        int n = 1 + RngInt(&rng, L->nNode - 1);
        int c = L->cell[n], i = c % cols, j = c / cols;
        if (j < 1 || n == L->boss || L->room[c - cols] != RM_EMPTY) continue;
        L->room[c - cols] = RM_HALLTOP;
        int x = RoomX(L, i), y = RoomY(L, j), floor = y + CH - 1;
        Carve(L, x + 1, y - CH, x + L->cw - 2, y - 1, MT_AIR);
        int sx = x + 2;
        for (int k = 0; k < 40; k++) { sx = x + 2 + RngInt(&rng, L->cw - 4); if (!ShaftNear(L, sx, y - CH, floor)) break; }
        int gy = y - 1;                                              /* Galerie auf Höhe des alten Bodens */
        int g0 = sx - 2 - RngInt(&rng, 2), g1 = sx + 2 + RngInt(&rng, 3);
        for (int gx = g0; gx <= g1; gx++) if (gx > x && gx < x + L->cw - 1 && TileGet(L, gx, gy) == MT_AIR) TileSet(L, gx, gy, MT_PLATFORM);
        for (int yy = gy; yy <= floor - 1; yy++) if (TileGet(L, sx, yy) != MT_SOLID) TileSet(L, sx, yy, MT_LADDER);
        AddChestSpot(L, g1 < x + L->cw - 1 ? g1 : sx, gy - 1, 1);
        p++;
    }

    /* ---- Geheimräume: hinter einer Scheinwand neben einem Raum ---- */
    int nSecret = conf->secrets > 0 ? conf->secrets : 2 + conf->branches / 3;
    int *secretCell = (int *)malloc(sizeof(int) * (nSecret > 0 ? nSecret : 1)), ns = 0;
    for (int guard = 0; ns < nSecret && guard < nSecret * 400; guard++) {
        int n = 1 + RngInt(&rng, L->nNode - 1);
        int c = L->cell[n], i = c % cols, j = c / cols, d = RngInt(&rng, 2) ? 1 : -1;
        if (n == L->boss || i + d < 0 || i + d >= cols || L->room[c + d] != RM_EMPTY || L->outdoor[c]) continue;
        int s = c + d, x = RoomX(L, i + d), y = RoomY(L, j);
        L->room[s] = RM_SECRET; secretCell[ns++] = s;
        Carve(L, x + 1, y + 2, x + L->cw - 2, y + CH - 2, MT_SECRET);
        CarveDoor(L, d > 0 ? i : i - 1, j, MT_SECRET);
        AddChestSpot(L, x + (d > 0 ? L->cw - 3 : 2), y + CH - 2, 2);
        AddChestSpot(L, x + L->cw / 2, y + CH - 2, 2);
    }

    /* ---- Ausstattung: Stufen, Plattformen, unebene Höhlendecken ---- */
    for (int n = 1; n < L->nNode; n++) {
        int c = L->cell[n], i = c % cols, j = c / cols;
        if (n == L->boss) continue;
        int x = RoomX(L, i), y = RoomY(L, j), floor = y + CH - 1;
        int hallAbove = j > 0 && L->room[c - cols] == RM_HALLTOP;
        double u = Rng01(&rng);
        if (u < 0.45 || hallAbove) {                                  /* Plattform zwei Kacheln über dem Boden */
            int len = 3 + RngInt(&rng, 3), px = x + 2 + RngInt(&rng, L->cw - 3 - len);
            int free_ = 1;
            for (int gx = px - 1; gx <= px + len; gx++) if (ShaftNear(L, gx, y, floor)) free_ = 0;
            if (free_) {
                for (int gx = px; gx < px + len; gx++) TileSet(L, gx, floor - 2, MT_PLATFORM);
                if (RngInt(&rng, 2)) AddChestSpot(L, px + RngInt(&rng, len), floor - 3, 1);
            }
        } else if (u < 0.75) {                                       /* Steinstufe(n) zum Überspringen */
            int px = x + 3 + RngInt(&rng, L->cw - 7), len = 1 + RngInt(&rng, 2);
            int free_ = 1;
            for (int gx = px - 1; gx <= px + len; gx++) if (ShaftNear(L, gx, y, floor + 1)) free_ = 0;
            if (free_) for (int gx = px; gx < px + len; gx++) TileSet(L, gx, floor - 1, MT_SOLID);
        }
        if (!L->outdoor[c] && !hallAbove && conf->style == MAPSTYLE_FIELD) {          /* Tropfsteine an der Decke */
            for (int gx = x + 1; gx < x + L->cw - 1; gx++) {
                int top = TileGet(L, gx, y - 1) == MT_SOLID;
                if (top && Rng01(&rng) < 0.28 && !ShaftNear(L, gx, y - 1, y + 1) && TileGet(L, gx, y + 2) == MT_AIR) TileSet(L, gx, y, MT_SOLID);
            }
        }
        if (childCount[n] == 0) { int tx, ty; if (RandomStand(L, &rng, i, j, &tx, &ty)) AddChestSpot(L, tx, ty, 1); }
    }
    /* weitere Kistenplätze in allen Räumen */
    for (int n = 1; n < L->nNode; n++) {
        int c = L->cell[n], tx, ty;
        for (int k = 0; k < 2; k++) if (RandomStand(L, &rng, c % cols, c / cols, &tx, &ty)) AddChestSpot(L, tx, ty, 0);
    }

    /* ---- Wegbaum (Wegpunkte auf Kopfhöhe des Helden), Route, Weglänge ---- */
    for (int n = 0; n < L->nNode; n++) {
        int c = L->cell[n], x = RoomX(L, c % cols) + L->cw / 2, y = RoomY(L, c / cols) + CH - 2;
        for (int k = 0; k < L->cw; k++) {                             /* nächste freie Stehfläche zur Raummitte */
            int cx = x + ((k & 1) ? (k + 1) / 2 : -(k / 2));
            if (Standable(L, cx, y)) { x = cx; break; }
        }
        L->nx[n] = (x + 0.5) * MG_TILE; L->ny[n] = (y + 1) * MG_TILE - MG_HERO_HH;
    }
    for (int n = 1; n <= L->boss; n++) L->pathLen += hypot(L->nx[n] - L->nx[n - 1], L->ny[n] - L->ny[n - 1]);
    for (int n = L->boss + 1; n < L->nNode; n++) if (conf->tourBranches) L->pathLen += hypot(L->nx[n] - L->nx[L->parent[n]], L->ny[n] - L->ny[L->parent[n]]) * 0.6;
    L->startX = L->nx[0]; L->startY = L->ny[0];
    L->startDx = 1; L->startDy = 0;
    L->nWay = L->boss + 1 < MAPGEN_MAX_WAY ? L->boss + 1 : MAPGEN_MAX_WAY;
    L->way = (double *)malloc(sizeof(double) * 2 * L->nWay);
    for (int n = 0; n < L->nWay; n++) { L->way[2 * n] = L->nx[n]; L->way[2 * n + 1] = L->ny[n]; }

    /* ---- Monster ---- */
    L->spawn = (MgSpawn *)malloc(sizeof(MgSpawn) * MAPGEN_MAX_SPAWN);
    {
        Rng sr; RngSeed(&sr, conf->seed, 0x5A, 3);
        int total = (int)(conf->monsters * conf->densityMul + 0.5);
        if (total > MAPGEN_MAX_SPAWN - 200) total = MAPGEN_MAX_SPAWN - 200;
        /* Räume, in denen Gegner stehen (nicht am Start) */
        int *cand = (int *)malloc(sizeof(int) * (L->nNode + ns + 1)), nc = 0;
        for (int n = 1; n < L->nNode; n++) if (abs(L->cell[n] % cols - L->cell[0] % cols) + abs(L->cell[n] / cols - L->cell[0] / cols) > 1) cand[nc++] = L->cell[n];
        for (int s = 0; s < ns; s += 2) cand[nc++] = secretCell[s];
        for (int k = nc - 1; k > 0; k--) { int j = RngInt(&sr, k + 1), t = cand[k]; cand[k] = cand[j]; cand[j] = t; }
        for (int k = 0, guard = 0; nc > 0 && L->nSpawn < total && guard < total * 4; guard++, k++) {
            int c = cand[k % nc], tx, ty;
            if (!RandomStand(L, &sr, c % cols, c / cols, &tx, &ty)) continue;
            int pack = 1 + RngInt(&sr, 3);
            for (int m = 0; m < pack && L->nSpawn < total; m++) {
                int nx = tx + (m == 0 ? 0 : RngInt(&sr, 3) - 1);
                if (!Standable(L, nx, ty)) nx = tx;
                AddSpawn(L, (nx + 0.5) * MG_TILE + (Rng01(&sr) - 0.5) * 24, (ty + 1) * MG_TILE, SPAWN_NORMAL);
            }
        }
        free(cand);
        /* Zwischenbosse: Enden der Abzweige, sonst entlang des Hauptwegs */
        int left = conf->minibosses;
        for (int n = L->nNode - 1; n > 0 && left > 0; n--)
            if (childCount[n] == 0 && n != L->boss) { AddSpawn(L, L->nx[n], L->ny[n] + MG_HERO_HH, SPAWN_MINIBOSS); left--; }
        for (int k = 1, had = left; k <= had; k++) { int n = L->boss * k / (had + 1); if (n > 1) { AddSpawn(L, L->nx[n], L->ny[n] + MG_HERO_HH, SPAWN_MINIBOSS); left--; } }
        AddSpawn(L, L->nx[L->boss], L->ny[L->boss] + MG_HERO_HH, SPAWN_BOSS);
    }
    free(secretCell); free(childCount); free(path); free(dead);
    return L;
}

void MapgenFreeLayout(MapLayout *L) {
    if (!L) return;
    free(L->tile); free(L->room); free(L->outdoor); free(L->roomNode);
    free(L->nx); free(L->ny); free(L->parent); free(L->kind); free(L->cell);
    free(L->way); free(L->spawn); free(L->chest); free(L);
}

void MapgenLayoutInfo(const MapLayout *l, double *startX, double *startY, double *startDirX, double *startDirY,
                      const double **wayXY, int *nWay, const MgSpawn **spawns, int *nSpawn, double *pathLen) {
    if (startX) *startX = l->startX;
    if (startY) *startY = l->startY;
    if (startDirX) *startDirX = l->startDx;
    if (startDirY) *startDirY = l->startDy;
    if (wayXY) *wayXY = l->way;
    if (nWay) *nWay = l->nWay;
    if (spawns) *spawns = l->spawn;
    if (nSpawn) *nSpawn = l->nSpawn;
    if (pathLen) *pathLen = l->pathLen;
}

void MapgenLayoutGrid(const MapLayout *l, const unsigned char **tiles, int *tw, int *th, const MgChest **chests, int *nChest) {
    if (tiles) *tiles = l->tile;
    if (tw) *tw = l->tw;
    if (th) *th = l->th;
    if (chests) *chests = l->chest;
    if (nChest) *nChest = l->nChest;
}

/* Knoten des Raums, in dem die (kartenlokale) Position liegt; -1 = kein Wegraum */
int MapgenNodeAt(const MapLayout *l, double lx, double ly) {
    int i = ((int)(lx / MG_TILE) - l->ox), j = ((int)(ly / MG_TILE) - l->oy);
    if (i < 0 || j < 0) return j < 0 && i >= 0 && i / l->cw < l->cols ? l->roomNode[i / l->cw] : -1;
    i /= l->cw; j /= CH;
    if (i >= l->cols || j >= l->rows) return -1;
    int c = j * l->cols + i;
    if (l->room[c] == RM_HALLTOP && j + 1 < l->rows) c += l->cols;
    return l->roomNode[c];
}

/* ================================================================== */
/* Gestaltung: Themen je Kapitel / Stufe                              */
/* ================================================================== */

enum { TREE_LEAFY, TREE_CONIFER, TREE_DEAD, TREE_SNOW, TREE_CRYSTAL, TREE_EMBER, TREE_VOID };
enum { POND_WATER, POND_MUD, POND_ICE, POND_LAVA, POND_VOID, POND_BLOOD };

typedef struct {
    unsigned g1, g2, g3, verge;                 /* Boden: Grundfarben, Flecken, Wegrand */
    unsigned st1, st2, st3, gap;                /* Pflaster */
    unsigned roof1, roof2, wall, trim;          /* Gebäude / Mauern */
    unsigned water, shore;                      /* Teiche */
    unsigned trunk, leaf1, leaf2;               /* Bäume */
    unsigned glowc;                             /* Leuchtfarbe (Risse, Runen, Kristalle) */
    int    tree, pond;
    double houses, trees, ponds, gardens, decor, arches, glow, wallEdge, fenceEdge, hedgeEdge;
    double decay;
} Theme;

static unsigned Mix(unsigned a, unsigned b, double t) { return GfxMix(a, b, t); }

static void ThemeField(Theme *t, int v) {
    static const Theme T[10] = {
      /* 0 Grenzland: Dorf und Wiesen */
      { GC(92,150,64), GC(112,168,76), GC(150,122,84), GC(82,140,58), GC(150,140,128), GC(170,160,144), GC(124,116,106), GC(66,60,54),
        GC(178,86,60), GC(146,66,46), GC(218,204,172), GC(120,86,60), GC(70,130,190), GC(190,180,140), GC(96,66,40), GC(60,130,50), GC(86,158,62), GC(255,230,140),
        TREE_LEAFY, POND_WATER, 0.50, 0.55, 0.20, 0.30, 0.55, 0.30, 0.0, 0.25, 0.30, 0.20, 0 },
      /* 1 Dunkelwald */
      { GC(40,84,48), GC(52,100,56), GC(76,60,40), GC(34,74,42), GC(116,118,108), GC(132,134,122), GC(92,92,84), GC(48,48,44),
        GC(98,76,54), GC(78,58,40), GC(120,100,76), GC(70,52,36), GC(46,92,110), GC(70,90,70), GC(70,50,34), GC(28,82,46), GC(42,108,60), GC(160,255,170),
        TREE_CONIFER, POND_WATER, 0.18, 1.00, 0.16, 0.05, 0.45, 0.25, 0.0, 0.10, 0.20, 0.50, 0 },
      /* 2 Sumpf der Vergessenen */
      { GC(84,98,52), GC(98,112,60), GC(72,58,40), GC(70,86,44), GC(116,112,96), GC(132,126,108), GC(94,90,76), GC(52,48,40),
        GC(90,76,52), GC(70,60,42), GC(108,98,74), GC(64,52,36), GC(78,96,58), GC(96,88,56), GC(66,54,38), GC(78,102,50), GC(98,124,58), GC(190,255,120),
        TREE_DEAD, POND_MUD, 0.20, 0.55, 0.60, 0.05, 0.50, 0.20, 0.0, 0.15, 0.15, 0.40, 0 },
      /* 3 Aschewüste */
      { GC(150,130,108), GC(170,148,120), GC(112,100,88), GC(140,120,100), GC(132,120,110), GC(150,138,126), GC(104,94,86), GC(60,54,50),
        GC(72,62,58), GC(54,46,44), GC(110,98,88), GC(60,52,48), GC(36,32,34), GC(70,62,58), GC(52,42,38), GC(70,60,52), GC(90,76,64), GC(255,150,60),
        TREE_EMBER, POND_BLOOD, 0.35, 0.18, 0.12, 0.00, 0.60, 0.25, 0.25, 0.30, 0.05, 0.05, 0 },
      /* 4 Frostgipfel */
      { GC(226,234,242), GC(242,247,252), GC(176,198,222), GC(214,226,238), GC(166,182,200), GC(186,200,216), GC(130,146,166), GC(80,92,110),
        GC(238,242,248), GC(192,204,220), GC(150,166,186), GC(110,124,144), GC(150,204,234), GC(220,236,248), GC(88,70,60), GC(224,236,246), GC(190,212,232), GC(150,230,255),
        TREE_SNOW, POND_ICE, 0.30, 0.55, 0.22, 0.00, 0.45, 0.25, 0.0, 0.20, 0.20, 0.05, 0 },
      /* 5 Kristallhöhlen */
      { GC(58,56,76), GC(72,68,94), GC(40,38,54), GC(52,50,70), GC(92,88,114), GC(110,106,134), GC(70,66,90), GC(30,28,42),
        GC(84,80,104), GC(64,60,82), GC(100,96,124), GC(70,66,90), GC(40,110,170), GC(90,130,190), GC(70,60,84), GC(90,200,255), GC(220,110,255), GC(120,240,255),
        TREE_CRYSTAL, POND_WATER, 0.10, 0.70, 0.35, 0.00, 0.45, 0.30, 0.55, 0.30, 0.0, 0.0, 0 },
      /* 6 Verlorene Stadt */
      { GC(112,108,102), GC(128,124,116), GC(80,76,70), GC(100,98,92), GC(88,90,94), GC(104,106,110), GC(70,72,76), GC(36,36,40),
        GC(122,116,108), GC(98,94,88), GC(154,146,134), GC(110,104,96), GC(64,70,70), GC(80,80,74), GC(60,50,40), GC(66,80,56), GC(80,94,64), GC(255,200,120),
        TREE_DEAD, POND_MUD, 0.80, 0.18, 0.12, 0.00, 0.85, 0.40, 0.05, 0.40, 0.0, 0.0, 0 },
      /* 7 Vulkanschmiede */
      { GC(54,46,46), GC(70,58,54), GC(34,28,28), GC(48,40,40), GC(78,70,70), GC(94,84,82), GC(60,52,52), GC(24,20,20),
        GC(70,60,64), GC(52,44,48), GC(96,84,84), GC(160,70,30), GC(255,110,30), GC(60,40,36), GC(44,34,30), GC(80,50,40), GC(110,60,44), GC(255,140,40),
        TREE_EMBER, POND_LAVA, 0.40, 0.14, 0.45, 0.00, 0.55, 0.30, 0.80, 0.30, 0.0, 0.0, 0 },
      /* 8 Schattenreich */
      { GC(44,30,66), GC(58,40,84), GC(28,20,44), GC(40,28,60), GC(70,56,96), GC(88,70,118), GC(54,42,76), GC(20,14,34),
        GC(40,28,56), GC(30,20,44), GC(66,48,88), GC(140,80,220), GC(30,10,60), GC(90,50,150), GC(34,22,48), GC(70,30,110), GC(110,50,170), GC(190,110,255),
        TREE_VOID, POND_VOID, 0.35, 0.40, 0.35, 0.00, 0.55, 0.30, 0.70, 0.30, 0.0, 0.0, 0 },
      /* 9 Der Abgrund */
      { GC(80,24,24), GC(104,32,30), GC(40,12,14), GC(70,20,22), GC(96,56,52), GC(116,70,64), GC(70,40,38), GC(24,8,8),
        GC(48,16,18), GC(32,10,12), GC(100,50,46), GC(255,60,40), GC(170,10,10), GC(120,30,24), GC(40,16,16), GC(110,20,20), GC(150,36,30), GC(255,80,50),
        TREE_VOID, POND_BLOOD, 0.35, 0.22, 0.50, 0.00, 0.60, 0.30, 0.90, 0.30, 0.0, 0.0, 0 },
    };
    *t = T[v < 0 ? 0 : v > 9 ? 9 : v];
    t->decay = v / 9.0;
}

static void ThemeTemple(Theme *t, int v) {
    double k = v / 9.0;
    memset(t, 0, sizeof *t);
    t->g1 = Mix(GC(228,224,214), GC(52,34,44), k); t->g2 = Mix(GC(244,240,232), GC(78,48,56), k); t->g3 = Mix(GC(190,186,200), GC(30,18,28), k);
    t->verge = Mix(GC(200,196,186), GC(40,26,34), k);
    t->st1 = Mix(GC(236,232,222), GC(66,42,52), k); t->st2 = Mix(GC(250,247,240), GC(92,56,64), k); t->st3 = Mix(GC(206,200,214), GC(44,28,40), k);
    t->gap = Mix(GC(150,146,150), GC(16,8,14), k);
    t->roof1 = Mix(GC(120,116,134), GC(40,24,34), k); t->roof2 = Mix(GC(96,92,112), GC(28,16,24), k);
    t->wall = Mix(GC(150,146,164), GC(60,34,46), k); t->trim = Mix(GC(236,208,120), GC(255,90,50), k);
    t->water = Mix(GC(80,160,230), GC(160,20,20), k); t->shore = Mix(GC(190,210,230), GC(80,30,30), k);
    t->trunk = Mix(GC(200,196,190), GC(70,50,50), k); t->leaf1 = Mix(GC(255,236,140), GC(255,70,40), k); t->leaf2 = Mix(GC(160,210,255), GC(180,30,70), k);
    t->glowc = k < 0.35 ? Mix(GC(255,226,130), GC(130,230,255), k / 0.35) : Mix(GC(130,230,255), GC(255,60,40), (k - 0.35) / 0.65);
    t->tree = TREE_CRYSTAL; t->pond = k < 0.5 ? POND_WATER : POND_BLOOD;
    t->houses = 0.35; t->ponds = 0.15; t->decor = 0.65; t->arches = 0.85; t->glow = 0.25 + 0.6 * k;
    t->decay = k;
}

static void ThemeRuins(Theme *t, int v) {
    double k = v / 9.0;
    memset(t, 0, sizeof *t);
    t->g1 = Mix(GC(96,140,70), GC(70,50,46), k); t->g2 = Mix(GC(116,158,80), GC(96,58,52), k); t->g3 = Mix(GC(150,128,92), GC(40,26,26), k);
    t->verge = Mix(GC(84,130,62), GC(60,40,38), k);
    t->st1 = Mix(GC(190,178,150), GC(96,84,80), k); t->st2 = Mix(GC(210,198,170), GC(120,98,92), k); t->st3 = Mix(GC(160,148,126), GC(70,58,56), k);
    t->gap = Mix(GC(84,76,60), GC(20,14,14), k);
    t->roof1 = Mix(GC(176,98,70), GC(60,30,28), k); t->roof2 = Mix(GC(150,80,56), GC(44,22,20), k);
    t->wall = Mix(GC(206,194,166), GC(104,88,84), k); t->trim = Mix(GC(240,230,200), GC(255,120,60), k);
    t->water = Mix(GC(70,140,190), GC(170,30,20), k); t->shore = Mix(GC(190,180,150), GC(70,40,36), k);
    t->trunk = Mix(GC(96,70,44), GC(46,30,28), k); t->leaf1 = Mix(GC(56,128,50), GC(100,40,30), k); t->leaf2 = Mix(GC(84,156,62), GC(130,60,40), k);
    t->glowc = Mix(GC(255,236,170), GC(255,60,30), k);
    t->tree = k < 0.4 ? TREE_LEAFY : k < 0.7 ? TREE_DEAD : TREE_EMBER; t->pond = k < 0.5 ? POND_WATER : POND_BLOOD;
    t->houses = 0.55; t->trees = 0.45; t->ponds = 0.12; t->decor = 0.7; t->arches = 0.8; t->glow = 0.1 + 0.6 * k;
    t->wallEdge = 0.55; t->hedgeEdge = 0.15 * (1 - k);
    t->decay = 0.45 + 0.55 * k;
}

/* ================================================================== */
/* Kontext einer Karte (Layout + Variante)                            */
/* ================================================================== */
typedef struct {
    const MapLayout *L;
    int      style, variant;
    unsigned seed;
    Theme    th;
    double   wox, woy;            /* Weltposition der Karte (linke obere Ecke) */
} Ctx;

static void CtxInit(Ctx *c, const MapLayout *L, int layoutIdx, int variant) {
    c->L = L; c->style = L->conf.style; c->variant = variant;
    c->seed = L->conf.seed * 2654435761u + (unsigned)variant * 40503u;
    c->wox = (double)layoutIdx * MAP_GRID; c->woy = (double)variant * MAP_GRID;
    if (c->style == MAPSTYLE_TEMPLE) ThemeTemple(&c->th, variant);
    else if (c->style == MAPSTYLE_RUINS) ThemeRuins(&c->th, variant);
    else ThemeField(&c->th, variant);
}

static unsigned Shade(unsigned c, double f) {
    int r = (int)(GFX_R(c) * f), g = (int)(GFX_G(c) * f), b = (int)(GFX_B(c) * f);
    return GC(r < 0 ? 0 : r > 255 ? 255 : r, g < 0 ? 0 : g > 255 ? 255 : g, b < 0 ? 0 : b > 255 ? 255 : b);
}

/* ================================================================== */
/* Chunk berechnen (Seitenansicht)                                    */
/* ================================================================== */

typedef struct { Gfx *G, *O; const Ctx *c; int overlayUsed; } Pen;

static unsigned H2(const Ctx *c, int layer, int i, int j) { return GfxHash(GfxHash(i + layer * 100003, j), c->seed + layer * 977u); }
static double U01(unsigned h, int k) { return (GfxHash(h, (unsigned)k * 7919u + 13u) & 1023) / 1023.0; }

/* Raum, zu dem die Kachel gehört (-1 = Rand) */
static int RoomOf(const MapLayout *L, int tx, int ty) {
    int i = tx - L->ox, j = ty - L->oy;
    if (i < 0 || i >= L->cols * L->cw || j >= L->rows * CH) return -1;
    return (j < 0 ? 0 : j / CH) * L->cols + i / L->cw;
}
static int IsOutdoor(const MapLayout *L, int tx, int ty) {
    int r = RoomOf(L, tx, ty);
    if (r >= 0 && ty < L->oy + CH && L->outdoor[r]) return 1;
    return ty < L->oy && (L->outdoor[r >= 0 ? r : 0]);
}
/* gemauerter Raum (sonst Naturhöhle) */
static int IsBuilt(const Ctx *c, int tx, int ty) {
    int r = RoomOf(c->L, tx, ty);
    if (c->style != MAPSTYLE_FIELD) return 1;
    return r >= 0 && (GfxHash((unsigned)r, c->seed + 71) % 100) < (unsigned)(20 + c->th.houses * 50);
}

/* Fels / Mauerwerk (auch für die Scheinwände der Geheimräume) */
static unsigned RockPixel(const Ctx *c, double lx, double ly, int built) {
    const Theme *th = &c->th;
    unsigned id; double f1, f2;
    unsigned col;
    if (built) {
        double row = floor(ly / 32.0), shift = fmod(row, 2.0) * 32.0;
        double bx = floor((lx + shift) / 64.0), gx = lx + shift - bx * 64.0, gy = ly - row * 32.0;
        unsigned h = GfxHash((unsigned)(int)bx, (unsigned)(int)row + c->seed);
        col = Mix(th->roof1, c->style == MAPSTYLE_FIELD ? th->st3 : th->roof2, (h & 255) / 255.0);
        col = Shade(col, 0.82 + 0.2 * VNoise(lx / 17.0, ly / 17.0, c->seed + 4));
        if (gx < 3 || gy < 3) col = Mix(th->gap, col, 0.25);
        else if (gy < 6) col = Shade(col, 1.18);
    } else {
        Cells(lx, ly, 46, c->seed + 1, &id, &f1, &f2);
        col = Mix(th->g3, th->gap, 0.25 + (id & 255) / 600.0);
        col = Shade(col, 0.75 + 0.35 * Fbm(lx / 130.0, ly / 130.0, c->seed + 8) + 0.15 * (1.0 - f1 / 46.0));
        if (f2 - f1 < 3.0) col = Shade(col, 0.6);
    }
    if (th->glow > 0.1) {
        double cr = fabs(VNoise(lx / 140.0, ly / 140.0, c->seed + 34) - 0.5);
        if (cr < 0.007 * th->glow) col = Mix(col, th->glowc, 0.4);
    }
    return col;
}

/* Hintergrund hinter den Figuren */
static unsigned BackPixel(const Ctx *c, double lx, double ly, int tx, int ty) {
    const Theme *th = &c->th;
    const MapLayout *L = c->L;
    if (IsOutdoor(L, tx, ty)) {
        double bottom = (L->oy + CH - 1) * MG_TILE, k = ly / bottom;
        unsigned top = c->style == MAPSTYLE_FIELD && c->variant >= 7 ? GC(26, 10, 36) : GC(84, 140, 210);
        unsigned low = c->style == MAPSTYLE_FIELD && c->variant >= 7 ? Mix(th->g1, GC(90, 30, 50), 0.5) : Mix(th->g2, GC(220, 232, 240), 0.72);
        unsigned col = Mix(top, low, k < 0 ? 0 : k > 1 ? 1 : k);
        double cloud = Fbm(lx / 420.0, ly / 150.0, c->seed + 90);
        if (cloud > 0.58) col = Mix(col, GC(250, 250, 255), (cloud - 0.58) * 2.2 * (1.0 - th->glow * 0.7));
        double hill = bottom - 90 - 120 * Fbm(lx / 560.0, 3.0, c->seed + 91);
        if (ly > hill) col = Mix(col, th->g1, 0.55);
        double hill2 = bottom - 40 - 90 * Fbm(lx / 260.0, 9.0, c->seed + 92);
        if (ly > hill2) col = Mix(col, Shade(th->g1, 0.75), 0.72);
        return col;
    }
    if (IsBuilt(c, tx, ty)) {
        double row = floor(ly / 48.0), shift = fmod(row, 2.0) * 48.0;
        double gx = fmod(lx + shift, 96.0), gy = ly - row * 48.0;
        unsigned col = Shade(Mix(th->wall, th->gap, 0.62), 0.78 + 0.22 * Fbm(lx / 190.0, ly / 190.0, c->seed + 6));
        if (gx < 3 || gy < 3) col = Shade(col, 0.72);
        return col;
    }
    double n = Fbm(lx / 210.0, ly / 210.0, c->seed + 31), m = VNoise(lx / 46.0, ly / 46.0, c->seed + 32);
    unsigned col = Mix(Shade(th->g3, 0.42), Shade(th->g1, 0.46), n);
    col = Shade(col, 0.86 + 0.28 * m);
    return col;
}

/* Kachel-Art, wie sie im Bild erscheint: Scheinwände/Geheimräume sehen im Overlay wie Fels aus */
static int LooksSolid(int t) { return t == MT_SOLID || t == MT_SECRET; }

/* Ausstattung je Kachel. Alle Teile ragen höchstens zwei Kacheln über ihre eigene hinaus. */
static void DrawTileDecor(Pen *p, int tx, int ty) {
    const Ctx *c = p->c;
    const MapLayout *L = c->L;
    const Theme *th = &c->th;
    Gfx *G = p->G, *O = p->O;
    int t = TileGet(L, tx, ty);
    double x = tx * MG_TILE, y = ty * MG_TILE, T = MG_TILE;
    unsigned h = H2(c, 7, tx, ty);
    if (t == MT_LADDER) {
        unsigned wd = Shade(Mix(th->trunk, GC(190, 140, 80), 0.45), 1.05);
        GfxLine(G, x + 14, y, x + 14, y + T, 8, Shade(wd, 0.55)); GfxLine(G, x + 50, y, x + 50, y + T, 8, Shade(wd, 0.55));
        GfxLine(G, x + 13, y, x + 13, y + T, 4, wd); GfxLine(G, x + 49, y, x + 49, y + T, 4, wd);
        for (int k = 0; k < 4; k++) { GfxLine(G, x + 14, y + 8 + k * 16, x + 50, y + 8 + k * 16, 7, Shade(wd, 0.55)); GfxLine(G, x + 14, y + 7 + k * 16, x + 50, y + 7 + k * 16, 3, wd); }
        return;
    }
    if (t == MT_ROPE) {
        unsigned rp = Mix(GC(206, 172, 110), th->trunk, 0.25);
        GfxLine(G, x + 32, y, x + 32, y + T, 9, Shade(rp, 0.55));
        GfxLine(G, x + 32, y, x + 32, y + T, 5, rp);
        for (int k = 0; k < 5; k++) GfxLine(G, x + 28, y + k * 13 + 8, x + 36, y + k * 13 + 2, 2.5, Shade(rp, 0.7));
        if (TileGet(L, tx, ty - 1) != MT_ROPE) { GfxCircle(G, x + 32, y + 4, 8, Shade(rp, 0.6), 1); GfxCircle(G, x + 32, y + 4, 4, rp, 1); }
        return;
    }
    if (t == MT_PLATFORM) {
        unsigned wd = c->style == MAPSTYLE_FIELD ? Shade(Mix(th->trunk, GC(176, 128, 74), 0.4), 1.0) : Mix(th->st2, th->trim, 0.2);
        GfxRRect(G, x, y, x + T, y + 18, 3, Shade(wd, 0.55), 1);
        GfxRRect(G, x + 1, y + 1, x + T - 1, y + 13, 2, wd, 1);
        GfxLine(G, x + 2, y + 3, x + T - 2, y + 3, 2, Shade(wd, 1.3));
        if (TileGet(L, tx - 1, ty) != MT_PLATFORM) GfxLine(G, x + 6, y + 16, x + 24, y + 38, 6, Shade(wd, 0.6));
        if (TileGet(L, tx + 1, ty) != MT_PLATFORM) GfxLine(G, x + 58, y + 16, x + 40, y + 38, 6, Shade(wd, 0.6));
        return;
    }
    if (t != MT_AIR && t != MT_SECRET) return;
    int below = TileGet(L, tx, ty + 1), above = TileGet(L, tx, ty - 1);
    double u = U01(h, 1);
    if (below == MT_SOLID) {                                        /* auf dem Boden */
        double gy = y + T;
        if (IsOutdoor(L, tx, ty)) {
            if (u < 0.07 * (0.4 + th->trees)) {                     /* Baum im Hintergrund */
                double r = 30 + 26 * U01(h, 2);
                GfxLine(G, x + 32, gy, x + 32, gy - r * 2.1, 12, Shade(th->trunk, 0.9));
                if (th->tree == TREE_DEAD || th->tree == TREE_EMBER) {
                    for (int k = 0; k < 5; k++) { double a = -2.6 + k * 0.5; GfxLine(G, x + 32, gy - r * 1.7, x + 32 + cos(a) * r, gy - r * 1.7 + sin(a) * r, 5, th->trunk); }
                    if (th->tree == TREE_EMBER) GfxCircle(G, x + 32, gy - r * 2.1, 7, th->glowc, 0.8);
                } else if (th->tree == TREE_CONIFER || th->tree == TREE_SNOW) {
                    for (int k = 0; k < 4; k++) { double w = r * (1.0 - k * 0.2), by = gy - r * 0.9 - k * r * 0.55; double pt[6] = { x + 32 - w, by, x + 32 + w, by, x + 32, by - r * 0.9 }; GfxPoly(G, pt, 3, Mix(th->leaf1, th->leaf2, k / 3.0), 1); }
                } else {
                    for (int k = 0; k < 6; k++) GfxCircle(G, x + 32 + (U01(h, 3 + k) - 0.5) * r * 1.5, gy - r * 2.2 + (U01(h, 10 + k) - 0.5) * r, r * 0.55, Mix(th->leaf1, th->leaf2, U01(h, 20 + k)), 1);
                }
            }
        } else if (u < 0.035) {                                     /* Fass / Kiste / Säulenstumpf (Deko hinten) */
            if (c->style == MAPSTYLE_FIELD) { unsigned wd = Shade(th->trunk, 1.15); GfxRRect(G, x + 14, gy - 46, x + 50, gy, 8, Shade(wd, 0.6), 1); GfxRRect(G, x + 17, gy - 43, x + 47, gy - 2, 7, wd, 1); GfxLine(G, x + 14, gy - 34, x + 50, gy - 34, 4, GC(70, 66, 64)); GfxLine(G, x + 14, gy - 12, x + 50, gy - 12, 4, GC(70, 66, 64)); }
            else { GfxRRect(G, x + 14, gy - 58, x + 50, gy, 3, Shade(th->st2, 0.7), 1); GfxRRect(G, x + 10, gy - 66, x + 54, gy - 56, 2, Shade(th->st1, 0.85), 1); GfxCircle(G, x + 32, gy - 76, 9, th->glowc, 0.9); }
        } else if (u < 0.05 && th->ponds > 0) {                     /* Pfütze / Lache */
            GfxEllipse(G, x + 32, gy - 2, 38, 7, th->water, 0.9);
        }
        double v = U01(h, 30);                                      /* Vordergrund: die Figuren laufen dahinter */
        if (v < 0.10) {
            unsigned lc = th->pond == POND_ICE ? GC(220, 234, 248) : Mix(th->leaf1, th->verge, 0.4);
            for (int k = 0; k < 7; k++) { double bx = x + 8 + k * 8; GfxLine(O, bx, gy + 2, bx + (U01(h, 40 + k) - 0.5) * 14, gy - 16 - 18 * U01(h, 50 + k), 3.2, Shade(lc, 0.85 + 0.3 * U01(h, k))); }
            p->overlayUsed = 1;
        } else if (v < 0.125) {                                     /* Busch bzw. Schutthaufen */
            for (int k = 0; k < 6; k++) GfxCircle(O, x + 32 + (U01(h, 40 + k) - 0.5) * 56, gy - 8 - 20 * U01(h, 50 + k), 14 + 8 * U01(h, 60 + k), c->style == MAPSTYLE_FIELD ? Mix(th->leaf1, th->leaf2, U01(h, k)) : Shade(th->st3, 0.7 + 0.5 * U01(h, k)), 1);
            p->overlayUsed = 1;
        } else if (v < 0.138 && above == MT_AIR && TileGet(L, tx, ty - 2) == MT_AIR && !IsOutdoor(L, tx, ty)) {    /* Säule im Vordergrund */
            double top = y - 2 * T;
            while (TileGet(L, tx, (int)(top / T) - 1) == MT_AIR && top > y - 6 * T) top -= T;
            unsigned st = Mix(th->st2, th->wall, 0.45);
            GfxRRect(O, x + 16, top, x + 48, gy, 2, Shade(st, 0.62), 1);
            GfxRRect(O, x + 20, top, x + 36, gy, 2, Shade(st, 0.85), 1);
            GfxRRect(O, x + 8, gy - 14, x + 56, gy, 3, Shade(st, 0.75), 1);
            GfxRRect(O, x + 8, top, x + 56, top + 14, 3, Shade(st, 0.75), 1);
            p->overlayUsed = 1;
        }
    }
    if (above == MT_SOLID && !IsOutdoor(L, tx, ty)) {               /* an der Decke */
        double v = U01(h, 31);
        if (v < 0.07) {                                             /* Ranken (Vordergrund) */
            double len = 34 + 90 * U01(h, 32);
            for (int k = 0; k < 2; k++) {
                double bx = x + 18 + k * 26, px = bx;
                for (double d = 0; d < len * (1.0 - 0.3 * k); d += 12) { double nx = bx + sin(d * 0.07 + k + (h & 7)) * 7; GfxLine(O, px, y + d, nx, y + d + 13, 3, Shade(th->leaf1, 0.75)); GfxCircle(O, nx + 4, y + d + 9, 4.5, Mix(th->leaf1, th->leaf2, U01(h, (int)d)), 1); px = nx; }
            }
            p->overlayUsed = 1;
        } else if (v < 0.12) {                                      /* Tropfstein bzw. Kette mit Schale */
            if (c->style == MAPSTYLE_FIELD) { double pt[6] = { x + 12, y, x + 44, y, x + 28 + 8 * U01(h, 33), y + 30 + 30 * U01(h, 34) }; GfxPoly(G, pt, 3, Shade(th->g3, 0.8), 1); }
            else { for (int k = 0; k < 5; k++) GfxRing(G, x + 32, y + 6 + k * 13, 4, 8, 2.5, GC(90, 86, 84), 1); GfxEllipse(G, x + 32, y + 76, 17, 7, th->trim, 1); GfxCircle(G, x + 32, y + 68, 9, th->glowc, 0.9); GfxCircle(G, x + 32, y + 68, 30, th->glowc, 0.14); }
        }
    }
    if (t == MT_AIR && below == MT_AIR && above == MT_AIR && !IsOutdoor(L, tx, ty)) {   /* an der Wand */
        double v = U01(h, 35);
        if (v < 0.014) {                                            /* Fackel */
            GfxCircle(G, x + 32, y + 26, 70, th->glowc, 0.07); GfxCircle(G, x + 32, y + 26, 34, th->glowc, 0.14);
            GfxLine(G, x + 32, y + 36, x + 32, y + 62, 8, th->trunk);
            GfxEllipse(G, x + 32, y + 26, 9, 15, Mix(th->glowc, GC(255, 120, 30), 0.55), 1);
            GfxEllipse(G, x + 32, y + 30, 5, 8, GC(255, 240, 190), 1);
        } else if (v < 0.026 && IsBuilt(c, tx, ty)) {               /* Fenster */
            GfxRRect(G, x + 14, y + 4, x + 50, y + 62, 17, Shade(th->trim, 0.8), 1);
            GfxRRect(G, x + 18, y + 8, x + 46, y + 58, 14, Mix(GC(18, 20, 44), th->glowc, 0.22), 1);
            GfxLine(G, x + 32, y + 8, x + 32, y + 58, 3, Shade(th->trim, 0.7)); GfxLine(G, x + 18, y + 34, x + 46, y + 34, 3, Shade(th->trim, 0.7));
        } else if (v < 0.03 && !IsBuilt(c, tx, ty)) {               /* Kristalle */
            unsigned cc = (h & 1) ? th->glowc : th->leaf2;
            GfxCircle(G, x + 32, y + 40, 46, cc, 0.10);
            for (int k = 0; k < 4; k++) { double bx = x + 14 + k * 12, hh = 18 + 30 * U01(h, 40 + k); double pt[6] = { bx - 7, y + 58, bx + 7, y + 58, bx + (k - 1.5) * 7, y + 58 - hh }; GfxPoly(G, pt, 3, Shade(cc, 0.8 + 0.12 * k), 0.95); }
        }
    }
}

static void RenderCore(const Ctx *c, int cx, int cy, int S, unsigned char *coll, unsigned *ground, unsigned *overlay, int *hasOverlay) {
    const MapLayout *L = c->L;
    const Theme *th = &c->th;
    double lx0 = (double)cx * S - c->wox, ly0 = (double)cy * S - c->woy;
    if (coll) {
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++)
            coll[(size_t)y * S + x] = TileGet(L, (int)floor((lx0 + x) / MG_TILE), (int)floor((ly0 + y) / MG_TILE)) == MT_SOLID;
    }
    if (!ground) return;
    int any = 0;
    memset(overlay, 0, (size_t)S * S * 4);
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        double lx = lx0 + x + 0.5, ly = ly0 + y + 0.5;
        size_t at = (size_t)y * S + x;
        if (lx < 0 || ly < 0 || lx >= L->conf.width || ly >= L->conf.height) { ground[at] = GC(10, 8, 12) | 0xFF000000u; continue; }
        int tx = (int)(lx / MG_TILE), ty = (int)(ly / MG_TILE);
        int t = TileGet(L, tx, ty);
        double gx = lx - tx * MG_TILE, gy = ly - ty * MG_TILE;
        unsigned col;
        if (t == MT_SOLID) {
            int built = c->style != MAPSTYLE_FIELD;
            col = RockPixel(c, lx, ly, built);
            int up = TileGet(L, tx, ty - 1);
            if (!LooksSolid(up)) {                                  /* begehbare Oberkante */
                double edge = 11 + 6 * VNoise(lx / 13.0, ty * 3.1, c->seed + 44);
                if (c->style == MAPSTYLE_TEMPLE) { if (gy < 14) col = gy < 4 ? th->trim : Mix(th->st1, th->st2, 0.5); else if (gy < 19) col = Shade(col, 0.6); }
                else if (built) { if (gy < 15) col = Shade(Mix(th->st1, th->st2, (GfxHash((unsigned)(lx / 40), ty) & 255) / 255.0), gy < 4 ? 1.2 : 0.95); else if (gy < 19) col = Shade(col, 0.6); }
                else if (gy < edge) col = Shade(Mix(th->verge, th->g2, VNoise(lx / 7.0, ly / 7.0, c->seed + 45)), gy < 4 ? 1.22 : 1.0);
                else if (gy < edge + 16) col = Mix(col, th->g3, 0.5);
            } else if (!LooksSolid(TileGet(L, tx, ty + 1)) && gy > MG_TILE - 8) col = Shade(col, 0.55);
            if ((!LooksSolid(TileGet(L, tx - 1, ty)) && gx < 5) || (!LooksSolid(TileGet(L, tx + 1, ty)) && gx > MG_TILE - 5)) col = Shade(col, 0.66);
        } else {
            col = BackPixel(c, lx, ly, tx, ty);
            double dark = 1.0;                                      /* Schatten an Decke und Wänden */
            if (TileGet(L, tx, ty - 1) == MT_SOLID && gy < 26) dark *= 0.62 + 0.38 * gy / 26.0;
            if (TileGet(L, tx - 1, ty) == MT_SOLID && gx < 18) dark *= 0.72 + 0.28 * gx / 18.0;
            if (TileGet(L, tx + 1, ty) == MT_SOLID && gx > MG_TILE - 18) dark *= 0.72 + 0.28 * (MG_TILE - gx) / 18.0;
            if (dark < 1.0) col = Shade(col, dark);
        }
        ground[at] = col | 0xFF000000u;
    }
    Gfx G = { S, S, lx0, ly0, ground }, O = { S, S, lx0, ly0, overlay };
    Pen pen = { &G, &O, c, 0 };
    int tx0 = (int)floor(lx0 / MG_TILE) - 2, tx1 = (int)floor((lx0 + S) / MG_TILE) + 2;
    int ty0 = (int)floor(ly0 / MG_TILE) - 2, ty1 = (int)floor((ly0 + S) / MG_TILE) + 7;
    if (tx0 < 1) tx0 = 1;
    if (ty0 < 1) ty0 = 1;
    if (tx1 > L->tw - 2) tx1 = L->tw - 2;
    if (ty1 > L->th - 2) ty1 = L->th - 2;
    for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) DrawTileDecor(&pen, tx, ty);
    any = pen.overlayUsed;
    /* Scheinwände und Geheimräume: im Overlay wie Fels, die Figuren verschwinden darin */
    for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
        double lx = lx0 + x + 0.5, ly = ly0 + y + 0.5;
        if (lx < 0 || ly < 0) continue;
        int tx = (int)(lx / MG_TILE), ty = (int)(ly / MG_TILE);
        if (TileGet(L, tx, ty) != MT_SECRET) continue;
        int built = c->style != MAPSTYLE_FIELD;
        unsigned col = RockPixel(c, lx, ly, built);
        double crack = fabs(VNoise(lx / 30.0, ly / 30.0, c->seed + 77) - 0.5);       /* feine Risse als Hinweis */
        if (crack < 0.012) col = Shade(col, 0.6);
        overlay[(size_t)y * S + x] = col | 0xFF000000u;
        any = 1;
    }
    if (hasOverlay) *hasOverlay = any;
}

/* ================================================================== */
/* Verwaltung: Layout-Tabelle, Chunks, Threads                        */
/* ================================================================== */

typedef struct { MapLayout *L; int style, variants; } RegLayout;
static RegLayout gReg[MAPGEN_MAX_LAYOUTS];
static int gNumReg;

void MapgenRegister(int idx, MapLayout *l, int style, int variants) {
    if (idx < 0 || idx >= MAPGEN_MAX_LAYOUTS) return;
    gReg[idx].L = l; gReg[idx].style = style; gReg[idx].variants = variants;
    if (idx >= gNumReg) gNumReg = idx + 1;
}

void MapgenRenderChunk(int layoutIdx, int variant, int cx, int cy, int S, unsigned char *coll, unsigned *ground, unsigned *overlay, int *hasOverlay) {
    Ctx c;
    if (layoutIdx < 0 || layoutIdx >= gNumReg || !gReg[layoutIdx].L) return;
    CtxInit(&c, gReg[layoutIdx].L, layoutIdx, variant);
    int ho = 0;
    RenderCore(&c, cx, cy, S, coll, ground, overlay, &ho);
    if (hasOverlay) *hasOverlay = ho;
}


const LayoutConf *MapgenLayoutConfOf(int idx) {
    if (idx < 0 || idx >= gNumReg || !gReg[idx].L) return NULL;
    return &gReg[idx].L->conf;
}

/* Marker (nur engine-intern, für Werkzeuge): Wegbaum, Monster-Spawns, Kistenplätze, Start, Kartenrand.
 * rgba: S*S Pixel, wird transparent gefüllt und dann bemalt. */
void MapgenRenderMarkers(int layoutIdx, int variant, int cx, int cy, int S, unsigned *rgba) {
    memset(rgba, 0, (size_t)S * S * 4);
    if (layoutIdx < 0 || layoutIdx >= gNumReg || !gReg[layoutIdx].L) return;
    Ctx c; CtxInit(&c, gReg[layoutIdx].L, layoutIdx, variant);
    const MapLayout *L = c.L;
    double lx0 = (double)cx * S - c.wox, ly0 = (double)cy * S - c.woy, lx1 = lx0 + S, ly1 = ly0 + S;
    Gfx G = { S, S, lx0, ly0, rgba };
    double W = L->conf.width, H = L->conf.height;
    if (lx0 <= 12 && lx1 >= -12) GfxLine(&G, 0, -20, 0, H + 20, 10, GC(255, 60, 60));
    if (lx0 <= W + 12 && lx1 >= W - 12) GfxLine(&G, W, -20, W, H + 20, 10, GC(255, 60, 60));
    if (ly0 <= 12 && ly1 >= -12) GfxLine(&G, -20, 0, W + 20, 0, 10, GC(255, 60, 60));
    if (ly0 <= H + 12 && ly1 >= H - 12) GfxLine(&G, -20, H, W + 20, H, 10, GC(255, 60, 60));
    for (int i = 1; i < L->nNode; i++) {
        int p = L->parent[i];
        GfxLine(&G, L->nx[i], L->ny[i], L->nx[p], L->ny[p], 8, L->kind[i] ? GC(0, 170, 220) : GC(240, 200, 0));
    }
    for (int i = 0; i < L->nNode; i++) {
        double x = L->nx[i], y = L->ny[i];
        if (x < lx0 - 80 || x > lx1 + 80 || y < ly0 - 80 || y > ly1 + 80) continue;
        unsigned col = i == 0 ? GC(60, 230, 90) : i == L->boss ? GC(255, 40, 40) : L->kind[i] ? GC(0, 210, 255) : GC(255, 235, 40);
        GfxCircle(&G, x, y, 34, GC(255, 255, 255), 1);
        GfxCircle(&G, x, y, 26, col, 1);
    }
    for (int i = 0; i < L->nChest; i++) {
        double x = L->chest[i].x, y = L->chest[i].y;
        if (x < lx0 - 40 || x > lx1 + 40 || y < ly0 - 40 || y > ly1 + 40) continue;
        GfxRRect(&G, x - 14, y - 22, x + 14, y, 3, L->chest[i].rank == 2 ? GC(190, 90, 255) : GC(150, 100, 50), 1);
    }
    for (int i = 0; i < L->nSpawn; i++) {
        double x = L->spawn[i].x, y = L->spawn[i].y - 20;
        if (x < lx0 - 60 || x > lx1 + 60 || y < ly0 - 60 || y > ly1 + 60) continue;
        int role = L->spawn[i].role;
        unsigned col = role == SPAWN_BOSS ? GC(255, 0, 0) : role == SPAWN_MINIBOSS ? GC(255, 0, 255) : GC(255, 140, 0);
        double r = role == SPAWN_BOSS ? 44 : role == SPAWN_MINIBOSS ? 30 : 14;
        GfxCircle(&G, x, y, r + 4, GC(0, 0, 0), 0.8);
        GfxCircle(&G, x, y, r, col, 1);
    }
}

/* Übersicht (Werkzeuge/Tests): 1 = frei, je step Pixel ein Wert */
void MapgenOverview(int layoutIdx, int step, unsigned char *out, int w, int h) {
    if (layoutIdx < 0 || layoutIdx >= gNumReg || !gReg[layoutIdx].L) return;
    const MapLayout *L = gReg[layoutIdx].L;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) out[(size_t)y * w + x] = TileGet(L, (x * step + step / 2) / MG_TILE, (y * step + step / 2) / MG_TILE) != MT_SOLID;
}

/* ------------------------------------------------------------------ */
/* Chunk-Tabelle (nur Hauptthread)                                    */
/* ------------------------------------------------------------------ */

#define HBUCKETS 65536          /* viele Chunks (God-View): kurze Ketten */
static MapChunk *gTab[HBUCKETS];
static MapgenSettings gSet;
static MapgenHooks gHooks;
static int gS, gShift, gRunning, gSync;
static unsigned char *gDummyColl;
static atomic_long gMem;
static atomic_int gPending;
static double gNow, gLastSweep;
static MapChunk *gCache;

static SDL_mutex *gMu;
static SDL_cond *gCond;
static SDL_Thread *gThreads[64], *gPreGen;
static int gNThreads, gQuit;
static MapChunk *gReqHead, *gReqTail, *gCollHead, *gCollTail, *gGfxHead, *gGfxTail;
/* Fertige, noch nicht hochgeladene Grafiken: Worker (und der Hauptthread bei erneutem Bedarf) hängen unter gMu an gDoneHead an;
 * der Hauptthread übernimmt die Liste je Bild in das Feld gUpl und wählt nur daraus (statt die ganze Chunk-Tabelle zu durchsuchen).
 * Ein Chunk darin hat inUpl = 1 und wird nicht freigegeben. */
static MapChunk *gDoneHead;
static MapChunk **gUpl; static int gUplN, gUplCap;
/* Veraltet = im letzten vollständigen Bild nicht angefordert/gezeichnet (useStamp < gStaleBefore, das ist der Zeitpunkt des vorletzten
 * MapgenFrame-Aufrufs). So fallen die Aufträge einer verlassenen Ansicht (z. B. God-View -> Vollbild) schon im nächsten Bild heraus. */
static atomic_int gStaleBefore;
static int gPrevCallMs;
static int IsStale(const MapChunk *c) { return atomic_load(&c->useStamp) - atomic_load(&gStaleBefore) < 0; }

static unsigned HashKey(int cx, int cy) { return (GfxHash((unsigned)cx, (unsigned)cy) & (HBUCKETS - 1)); }

static MapChunk *Lookup(int cx, int cy) {
    if (gCache && gCache->cx == cx && gCache->cy == cy) return gCache;
    for (MapChunk *c = gTab[HashKey(cx, cy)]; c; c = c->hnext) if (c->cx == cx && c->cy == cy) { gCache = c; return c; }
    return NULL;
}

/* Warteschlangen: jede hat ihr eigenes Verkettungsfeld (ein Chunk kann in mehreren zugleich stehen):
 * mode 0 = Kollision (qnext), 1 = Anfragen (rnext), 2 = Grafik (gnext) */
static MapChunk **QNext(MapChunk *c, int mode) { return mode == 1 ? &c->rnext : mode == 2 ? &c->gnext : &c->qnext; }
static void Push(MapChunk **head, MapChunk **tail, MapChunk *c, int mode) {
    *QNext(c, mode) = NULL;
    if (*tail) *QNext(*tail, mode) = c; else *head = c;
    *tail = c;
}
static MapChunk *Pop(MapChunk **head, MapChunk **tail, int mode) {
    MapChunk *c = *head;
    if (!c) return NULL;
    *head = *QNext(c, mode);
    if (!*head) *tail = NULL;
    return c;
}

/* Interessenspunkte (Mitten der Ansichten): Hauptthread sammelt je Bild, MapgenFrame übergibt sie unter dem Mutex an die Worker */
#define MAX_INTEREST 16
static double gIntBuild[MAX_INTEREST][2], gInt[MAX_INTEREST][2];
static int gIntBuildN = 0, gIntN = 0;
void MapgenInterestAdd(double wx, double wy) {
    if (gIntBuildN < MAX_INTEREST) { gIntBuild[gIntBuildN][0] = wx; gIntBuild[gIntBuildN][1] = wy; gIntBuildN++; }
}
/* Abstand (zum Quadrat) der Chunk-Mitte zum nächsten Interessenspunkt; ohne Punkte 0 */
static double ChunkScore(const MapChunk *c) {
    if (gIntN == 0) return 0;
    double px = ((double)c->cx + 0.5) * gS, py = ((double)c->cy + 0.5) * gS, best = 1e300;
    for (int i = 0; i < gIntN; i++) { double dx = px - gInt[i][0], dy = py - gInt[i][1], d = dx * dx + dy * dy; if (d < best) best = d; }
    return best;
}
/* wie Pop, aber nimmt den Auftrag mit dem kleinsten Abstand (Aufruf unter gMu; durchsucht höchstens 512 Einträge) */
static MapChunk *PopBest(MapChunk **head, MapChunk **tail, int mode) {
    if (!*head) return NULL;
    if (gIntN == 0) return Pop(head, tail, mode);
    MapChunk *best = *head, *bestPrev = NULL, *prev = *head;
    double bs = ChunkScore(best);
    int n = 1;
    for (MapChunk *c = *QNext(*head, mode); c && n < 512; prev = c, c = *QNext(c, mode), n++) {
        double s = ChunkScore(c);
        if (s < bs) { bs = s; best = c; bestPrev = prev; }
    }
    if (bestPrev) *QNext(bestPrev, mode) = *QNext(best, mode); else *head = *QNext(best, mode);
    if (*tail == best) *tail = bestPrev;
    *QNext(best, mode) = NULL;
    return best;
}

static int StampNow(void) { return (int)(gHooks.now() * 1000.0); }

/* ------------------------------------------------------------------ */
/* Aufträge                                                           */
/* ------------------------------------------------------------------ */

static void MemAdd(long b) { atomic_fetch_add(&gMem, b); }

/* Kollision erzeugen (genau einmal je Chunk; claim) - wartet, falls ein anderer Thread es gerade tut, wenn wait=1 */
static void GenCollision(MapChunk *c, int wait) {
    if (atomic_load(&c->state) >= 1 || !c->valid) return;
    int expect = 0;
    if (atomic_compare_exchange_strong(&c->claim, &expect, 1)) {
        long sz = (long)gS * gS;
        unsigned char *buf = c->collBuf;
        if (!buf) { buf = (unsigned char *)malloc((size_t)sz); MemAdd(sz); c->collBuf = buf; }
        Ctx cx; CtxInit(&cx, gReg[c->layout].L, c->layout, c->variant);
        RenderCore(&cx, c->cx, c->cy, gS, buf, NULL, NULL, NULL);
        c->coll = buf;
        atomic_store(&c->state, 1);
    } else if (wait) {
        while (atomic_load(&c->state) < 1) SDL_Delay(1);
    }
}

static void GenGraphics(MapChunk *c) {
    if (atomic_load(&c->state) >= 2 || !c->valid) return;
    GenCollision(c, 0);
    long sz = (long)gS * gS * 4;
    unsigned *g = (unsigned *)malloc((size_t)sz), *o = (unsigned *)malloc((size_t)sz);
    int ho = 0;
    Ctx cx; CtxInit(&cx, gReg[c->layout].L, c->layout, c->variant);
    RenderCore(&cx, c->cx, c->cy, gS, NULL, g, o, &ho);
    c->hasOverlay = ho;
    if (!ho) { free(o); o = NULL; }
    MemAdd(sz * (ho ? 2 : 1));
    c->ground = g; c->overlay = o;
    atomic_store(&c->state, 2);
}

/* fertige Grafik zum Hochladen vormerken (von Workern und vom Hauptthread aufrufbar; nicht unter gMu aufrufen) */
static void MarkReady(MapChunk *c) {
    SDL_LockMutex(gMu);
    if (!atomic_load(&c->inUpl)) { atomic_store(&c->inUpl, 1); c->dnext = gDoneHead; gDoneHead = c; }
    SDL_UnlockMutex(gMu);
}

static void DoJob(MapChunk *c, int gfx) {
    if (!gfx) { GenCollision(c, 0); return; }
    if (IsStale(c)) {       /* nicht mehr im Blickfeld: später neu anfordern */
        SDL_LockMutex(gMu); c->wantGfx = 0; SDL_UnlockMutex(gMu);
        return;
    }
    GenGraphics(c);
    if (atomic_load(&c->state) >= 2) MarkReady(c);
}

static int WorkerMain(void *arg) {
    (void)arg;
    for (;;) {
        MapChunk *c = NULL; int gfx = 0;
        SDL_LockMutex(gMu);
        while (!gQuit) {
            if ((c = PopBest(&gCollHead, &gCollTail, 0))) { gfx = 0; break; }
            if ((c = PopBest(&gGfxHead, &gGfxTail, 2))) { gfx = 1; break; }
            SDL_CondWait(gCond, gMu);
        }
        SDL_UnlockMutex(gMu);
        if (!c) break;
        DoJob(c, gfx);
        atomic_fetch_sub(&c->jobs, 1);
        atomic_fetch_sub(&gPending, 1);
    }
    return 0;
}

/* Vorbereitungs-Thread: nimmt Anfragen entgegen, legt Puffer an und verteilt die Aufträge an die Worker */
static int PreGenMain(void *arg) {
    (void)arg;
    for (;;) {
        MapChunk *c;
        SDL_LockMutex(gMu);
        while (!gQuit && !(c = Pop(&gReqHead, &gReqTail, 1))) SDL_CondWait(gCond, gMu);
        if (gQuit) { SDL_UnlockMutex(gMu); break; }
        c->inReq = 0;
        int needColl = atomic_load(&c->state) < 1 && c->valid && c->wantColl, needGfx = c->wantGfx && atomic_load(&c->state) < 2 && c->valid;
        if (needGfx && IsStale(c)) { c->wantGfx = 0; needGfx = 0; }   /* schon wieder aus dem Bild */
        SDL_UnlockMutex(gMu);
        SDL_LockMutex(gMu);
        if (needColl && atomic_load(&c->claim) == 0) { atomic_fetch_add(&c->jobs, 1); atomic_fetch_add(&gPending, 1); Push(&gCollHead, &gCollTail, c, 0); SDL_CondBroadcast(gCond); }
        if (needGfx) { atomic_fetch_add(&c->jobs, 1); atomic_fetch_add(&gPending, 1); Push(&gGfxHead, &gGfxTail, c, 2); SDL_CondBroadcast(gCond); }
        SDL_UnlockMutex(gMu);
        atomic_fetch_sub(&c->jobs, 1);                         /* Anfrage erledigt */
        atomic_fetch_sub(&gPending, 1);
    }
    return 0;
}

/* Hauptthread: Anfrage in die Liste stellen */
static void Enqueue(MapChunk *c, int gfx) {
    if (!c->valid) return;
    int st = atomic_load(&c->state);
    if (st >= 2 || (!gfx && st >= 1)) return;
    if (gfx ? c->wantGfx : c->wantColl) return;                 /* schon angefragt */
    SDL_LockMutex(gMu);
    if (gfx) c->wantGfx = 1; else c->wantColl = 1;
    if (!c->inReq) {
        c->inReq = 1;
        atomic_fetch_add(&c->jobs, 1); atomic_fetch_add(&gPending, 1);
        Push(&gReqHead, &gReqTail, c, 1);
        SDL_CondBroadcast(gCond);
    }
    SDL_UnlockMutex(gMu);
}

/* ------------------------------------------------------------------ */
/* Öffentliche Schnittstelle                                          */
/* ------------------------------------------------------------------ */

static MapChunk *NewChunk(int cx, int cy) {
    MapChunk *c = (MapChunk *)calloc(1, sizeof *c);
    c->cx = cx; c->cy = cy; c->coll = gDummyColl;
    long wx = (long)cx * gS, wy = (long)cy * gS;
    c->layout = (int)(wx / MAP_GRID); c->variant = (int)(wy / MAP_GRID);
    c->valid = wx >= 0 && wy >= 0 && c->layout < gNumReg && gReg[c->layout].L && c->variant < gReg[c->layout].variants;
    if (c->valid) {
        const LayoutConf *lc = &gReg[c->layout].L->conf;
        long lx = wx - (long)c->layout * MAP_GRID, ly = wy - (long)c->variant * MAP_GRID;
        if (lx >= lc->width || ly >= lc->height) c->valid = 0;
    }
    c->lastUse = gNow; atomic_store(&c->useStamp, StampNow());
    unsigned k = HashKey(cx, cy);
    c->hnext = gTab[k]; gTab[k] = c;
    return c;
}

MapChunk *MapgenGetChunk(int cx, int cy, int create) {
    MapChunk *c = Lookup(cx, cy);
    if (!c) { if (!create) return NULL; c = NewChunk(cx, cy); }
    c->lastUse = gNow; atomic_store(&c->useStamp, StampNow());
    if (create) Enqueue(c, create == 1);
    if (create == 1 && atomic_load(&c->state) >= 2 && !c->uploaded && c->ground && !atomic_load(&c->inUpl)) MarkReady(c);   /* wieder gebraucht, war aus der Liste gefallen */
    return c;
}

int MapgenChunkSize(void) { return gS; }
void MapgenSetSync(int on) { gSync = on; }

/* Kachel an einer Weltposition; direkt aus dem Layout, unabhängig von den Kartenstücken */
int MapgenTileAt(int wx, int wy) {
    if (wx < 0 || wy < 0) return MT_SOLID;
    int li = wx / MAP_GRID, vi = wy / MAP_GRID;
    if (li >= gNumReg || !gReg[li].L || vi >= gReg[li].variants) return MT_SOLID;
    return TileGet(gReg[li].L, (wx - li * MAP_GRID) / MG_TILE, (wy - vi * MAP_GRID) / MG_TILE);
}
int MapgenCollision(int wx, int wy) { return MapgenTileAt(wx, wy) == MT_SOLID; }

void MapgenEnsureCollision(int wx, int wy) {
    MapChunk *c = MapgenGetChunk(wx >> gShift, wy >> gShift, 0);
    if (!c) c = NewChunk(wx >> gShift, wy >> gShift);
    c->lastUse = gNow;
    if (c->valid) GenCollision(c, 1);
}

long MapgenMemoryUsed(void) { return (long)atomic_load(&gMem); }
int MapgenPending(void) { return atomic_load(&gPending); }
void MapgenStats(int *chunks, int *full) {
    int n = 0, f = 0;
    for (int i = 0; i < HBUCKETS; i++) for (MapChunk *c = gTab[i]; c; c = c->hnext) { n++; if (atomic_load(&c->state) >= 2) f++; }
    if (chunks) *chunks = n;
    if (full) *full = f;
}

static void FreeChunk(MapChunk *c) {
    if (c->uploaded || c->texGround || c->texOverlay) { if (gHooks.release) gHooks.release(c); }
    long b = 0;
    if (c->collBuf) b += (long)gS * gS;
    if (c->ground || c->uploaded) b += (long)gS * gS * 4 * (c->hasOverlay ? 2 : 1);
    MemAdd(-b);
    free(c->collBuf); free(c->ground); free(c->overlay);
    unsigned k = HashKey(c->cx, c->cy);
    for (MapChunk **pp = &gTab[k]; *pp; pp = &(*pp)->hnext) if (*pp == c) { *pp = c->hnext; break; }
    if (gCache == c) gCache = NULL;
    free(c);
}

void MapgenFrame(void) {
    if (!gRunning) return;
    gNow = gHooks.now();
    atomic_store(&gStaleBefore, gPrevCallMs); gPrevCallMs = StampNow();
    /* fertige Grafiken in Texturen laden (begrenzt je Bild) */
    /* Interessenspunkte an die Worker übergeben */
    SDL_LockMutex(gMu);
    memcpy(gInt, gIntBuild, sizeof gInt); gIntN = gIntBuildN;
    MapChunk *done = gDoneHead; gDoneHead = NULL;                 /* fertige Grafiken der Worker übernehmen */
    SDL_UnlockMutex(gMu);
    gIntBuildN = 0;
    for (MapChunk *c = done, *nx; c; c = nx) {
        nx = c->dnext;
        if (gUplN == gUplCap) { gUplCap = gUplCap ? gUplCap * 2 : 256; gUpl = (MapChunk **)realloc(gUpl, (size_t)gUplCap * sizeof *gUpl); }
        gUpl[gUplN++] = c;
    }
    /* Liste aufräumen: nicht mehr gebrauchte fertige Grafiken fallen heraus (kommen bei erneutem Bedarf über MapgenGetChunk zurück) */
    for (int i = 0; i < gUplN; ) {
        MapChunk *c = gUpl[i];
        if (c->uploaded || atomic_load(&c->state) < 2 || !c->ground || gNow - c->lastUse > 3.0) { atomic_store(&c->inUpl, 0); gUpl[i] = gUpl[--gUplN]; }
        else i++;
    }
    /* die (höchstens 3) am dringendsten gebrauchten fertigen Grafiken laden: nächste zur Ansicht zuerst */
    for (int budget = 3; budget > 0 && gUplN > 0; budget--) {
        int bi = 0; double bs = 1e300;
        for (int i = 0; i < gUplN; i++) { double sc = ChunkScore(gUpl[i]); if (sc < bs) { bs = sc; bi = i; } }
        MapChunk *best = gUpl[bi];
        gUpl[bi] = gUpl[--gUplN];
        gHooks.upload(best);
        best->uploaded = 1;
        atomic_store(&best->inUpl, 0);
        /* Pixelpuffer sind jetzt frei, Texturspeicher gleich groß */
        free(best->ground); best->ground = NULL; free(best->overlay); best->overlay = NULL;
    }
    /* veraltete Grafik-Aufträge aus der Warteschlange streichen (Ansicht gewechselt / weit herausgezoomt und wieder hinein) */
    {
        SDL_LockMutex(gMu);
        MapChunk *prev = NULL, *c = gGfxHead;
        while (c) {
            MapChunk *nx = c->gnext;
            if (IsStale(c)) {
                if (prev) prev->gnext = nx; else gGfxHead = nx;
                if (gGfxTail == c) gGfxTail = prev;
                c->gnext = NULL; c->wantGfx = 0;
                atomic_fetch_sub(&c->jobs, 1); atomic_fetch_sub(&gPending, 1);
            } else prev = c;
            c = nx;
        }
        SDL_UnlockMutex(gMu);
    }
    if (gS && gSet.workers <= 0) {                                     /* ohne Threads: je Bild ein Auftrag im Hauptthread */
        MapChunk *c;
        SDL_LockMutex(gMu);
        while ((c = Pop(&gReqHead, &gReqTail, 1))) {
            c->inReq = 0;
            if (c->valid && c->wantColl && atomic_load(&c->state) < 1) { atomic_fetch_add(&c->jobs, 1); Push(&gCollHead, &gCollTail, c, 0); }
            if (c->valid && c->wantGfx && atomic_load(&c->state) < 2) { atomic_fetch_add(&c->jobs, 1); Push(&gGfxHead, &gGfxTail, c, 2); }
            atomic_fetch_sub(&c->jobs, 1); atomic_fetch_sub(&gPending, 1);
        }
        c = Pop(&gCollHead, &gCollTail, 0);
        int gfx = 0;
        if (!c) { c = Pop(&gGfxHead, &gGfxTail, 2); gfx = 1; }
        SDL_UnlockMutex(gMu);
        if (c) {
            if (!gfx) { GenCollision(c, 0); } else { GenGraphics(c); if (atomic_load(&c->state) >= 2) MarkReady(c); }
            atomic_fetch_sub(&c->jobs, 1);
        }
    }
    /* Speicher begrenzen: zuletzt benutzte zuerst verwerfen; Zeitüberschreitung */
    double limit = gSet.memoryMB * 1048576.0;
    int over = (double)atomic_load(&gMem) > limit;
    if (over || gNow - gLastSweep > 2.0) {
        gLastSweep = gNow;
        /* ein Durchgang über die Tabelle: die (höchstens 64) am längsten ungenutzten freigebbaren Chunks sammeln */
        enum { NCAND = 64 };
        MapChunk *cand[NCAND]; int nc = 0;
        for (int i = 0; i < HBUCKETS; i++) for (MapChunk *c = gTab[i]; c; c = c->hnext) {
            if (atomic_load(&c->jobs) > 0 || atomic_load(&c->inUpl) || gNow - c->lastUse < 1.0) continue;
            int timedOut = gSet.timeoutSec > 0 && gNow - c->lastUse > gSet.timeoutSec;
            int idle0 = atomic_load(&c->state) == 0 && gNow - c->lastUse > 10.0;          /* nie erzeugter Platzhalter */
            if (!timedOut && !over && !idle0) continue;
            int k = nc < NCAND ? nc++ : (c->lastUse < cand[NCAND - 1]->lastUse ? NCAND - 1 : -1);
            if (k < 0) continue;
            while (k > 0 && cand[k - 1]->lastUse > c->lastUse) { cand[k] = cand[k - 1]; k--; }
            cand[k] = c;
        }
        for (int i = 0; i < nc; i++) {
            MapChunk *c = cand[i];
            int timedOut = gSet.timeoutSec > 0 && gNow - c->lastUse > gSet.timeoutSec;
            int idle0 = atomic_load(&c->state) == 0 && gNow - c->lastUse > 10.0;
            if (!timedOut && !over && !idle0) continue;
            FreeChunk(c);
            over = (double)atomic_load(&gMem) > limit * 0.92;
        }
    }
}

void MapgenStart(const MapgenSettings *s, const MapgenHooks *hooks) {
    gSet = *s; gHooks = *hooks;
    int S = gSet.chunkSize;
    if (S < 128 || S > 4096 || (S & (S - 1))) S = 512;
    gSet.chunkSize = gS = S;
    gShift = 0; while ((1 << gShift) < S) gShift++;
    if (gSet.memoryMB < 32) gSet.memoryMB = 32;
    gDummyColl = (unsigned char *)malloc((size_t)S * S); memset(gDummyColl, 1, (size_t)S * S);
    gMu = SDL_CreateMutex(); gCond = SDL_CreateCond();
    gQuit = 0; gRunning = 1; gNow = gHooks.now(); gLastSweep = gNow;
    atomic_store(&gMem, 0); atomic_store(&gPending, 0);
    gNThreads = gSet.workers > 64 ? 64 : gSet.workers < 0 ? 0 : gSet.workers;
    if (gNThreads > 0) {
        gPreGen = SDL_CreateThread(PreGenMain, "mapgen-pre", NULL);
        for (int i = 0; i < gNThreads; i++) gThreads[i] = SDL_CreateThread(WorkerMain, "mapgen-worker", NULL);
    }
}

void MapgenStop(void) {
    if (!gRunning) return;
    SDL_LockMutex(gMu); gQuit = 1; SDL_CondBroadcast(gCond); SDL_UnlockMutex(gMu);
    if (gNThreads > 0) {
        SDL_WaitThread(gPreGen, NULL);
        for (int i = 0; i < gNThreads; i++) SDL_WaitThread(gThreads[i], NULL);
    }
    gRunning = 0;
    for (int i = 0; i < HBUCKETS; i++) while (gTab[i]) { MapChunk *c = gTab[i]; atomic_store(&c->jobs, 0); FreeChunk(c); }
    gReqHead = gReqTail = gCollHead = gCollTail = gGfxHead = gGfxTail = NULL;
    gDoneHead = NULL; gUplN = 0; free(gUpl); gUpl = NULL; gUplCap = 0;
    free(gDummyColl); gDummyColl = NULL;
    SDL_DestroyCond(gCond); SDL_DestroyMutex(gMu);
    gCache = NULL;
}

/* freier Arbeitsspeicher in MB (0 = unbekannt) */
double MapgenFreeRamMB(void) {
#ifdef SUPERPANOPTYCUS_UEFI
    extern size_t efi_mem_free(void);
    return (double)efi_mem_free() / 1048576.0;
#elif defined(_WIN32)
    MEMORYSTATUSEX m; m.dwLength = sizeof m;
    if (GlobalMemoryStatusEx(&m)) return (double)m.ullAvailPhys / 1048576.0;
    return 0;
#else
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return 0;
    char line[160]; double kb = 0;
    while (fgets(line, sizeof line, f)) if (sscanf(line, "MemAvailable: %lf kB", &kb) == 1) break;
    fclose(f);
    return kb / 1024.0;
#endif
}

void MapgenLayoutTree(const MapLayout *l, int *nNode, const double **x, const double **y, const int **parent, const int **kind, int *tourBranches) {
    *nNode = l->nNode; *x = l->nx; *y = l->ny; *parent = l->parent; *kind = l->kind; *tourBranches = l->conf.tourBranches;
}
