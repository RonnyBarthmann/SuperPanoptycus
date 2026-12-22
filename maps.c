/* Karten: erzeugte Kartenstücke (Chunks) zeichnen, Kollision abfragen. (wird von game.c eingebunden)
 * Die Erzeugung selbst steht in mapgen.c, die Layouts/Kapitel in data.c / data/maps.dat. */

#include <SDL.h>

static int MapRenderDistance;
static int mapsRunning = 0;

/* Hauptthread: fertige Pixel in Texturen laden */
static void MapChunkUpload(MapChunk *c) {
    int S = MapgenChunkSize();
    c->texGround = CreateImageFromPixels(S, S, c->ground);
    c->texOverlay = (c->hasOverlay && c->overlay) ? CreateImageFromPixels(S, S, c->overlay) : 0;
}
static void MapChunkRelease(MapChunk *c) {
    if (c->texGround) DestroyImage(c->texGround);
    if (c->texOverlay) DestroyImage(c->texOverlay);
    c->texGround = c->texOverlay = 0;
}
static double MapNow(void) { return GetTimeSeconds(); }

static void InitMaps(void) {
    if (mapsRunning) return;
    MapgenSettings s;
    s.chunkSize = (int)cfg.map_chunk_size;
    int w = (int)cfg.map_workers;
    if (w == 0) { w = SDL_GetCPUCount() - 1; if (w < 1) w = 1; if (w > 8) w = 8; }
    else if (w < 0) w = 0;
#ifdef SUPERPANOPTYCUS_UEFI
    /* Jeder Worker (+1 Vorbereitungs-Thread) belegt einen freien Hilfsprozessor; reicht es nicht, laeuft die Erzeugung im Hauptthread */
    { extern int efi_ap_free(void); int aps = efi_ap_free(); if (w > 0) { if (aps < 2) w = 0; else if (w > aps - 1) w = aps - 1; } }
#endif
    s.workers = w;
    double mem = cfg.map_memory_mb;
    if (mem <= 0) {
        double freeMB = MapgenFreeRamMB();
        mem = freeMB > 0 ? freeMB / 4.0 : 512.0;
        if (mem < 128) mem = 128;
        if (mem > 2048) mem = 2048;
    }
    s.memoryMB = mem;
    s.timeoutSec = cfg.map_timeout_seconds;
    MapgenHooks h = { MapChunkUpload, MapChunkRelease, MapNow };
    MapgenStart(&s, &h);
    mapsRunning = 1;
}

static void ShutdownMaps(void) {
    if (!mapsRunning) return;
    MapgenStop();
    mapsRunning = 0;
}

static void DrawImageScaled(int ImageID, double x, double y, double w, double h) {
    DrawImage(ImageID, (int)(x * scale), (int)(y * scale), (int)(w * scale + 0.999), (int)(h * scale + 0.999));
}

/* Abbildung Welt -> Bild für alle Zeichenfunktionen der Welt (Karte, Monster, Geschosse, Effekte ...):
 * Der Weltpunkt, den sie als Mittelpunkt (xPos, yPos) bekommen, liegt bei (gVX, gVY) in logischen Koordinaten, und
 * (gVW, gVH) ist die sichtbare Größe in logischen Einheiten. Normal ist das die Mitte der 1920x1080-Ansicht.
 * Die God-View ändert die Werte zusammen mit "scale" (Zoom). gMapReqMax begrenzt, wie viele Kartenstücke eine
 * Ansicht auf einmal anfordern darf (weit herausgezoomt würden sonst Tausende erzeugt). */
static double gVX = 960, gVY = 540, gVW = 1920, gVH = 1080;
static long   gMapReqMax = 1L << 30;
static int    gMapKeepBG = 0;            /* 1 = DrawMapLayer füllt den Hintergrund nicht (die God-View malt ihn selbst) */

/* Weit herausgezoomt: nur die gMapReqMax Chunks anfordern, die der Bildmitte (cx, cy) am nächsten liegen (Ring für Ring nach außen),
 * Ränder des Rechtecks [px0..px1] x [py0..py1] werden dabei beschnitten. */
static void MapRequestNearest(int px0, int px1, int py0, int py1, int cx, int cy, long maxN) {
    cx = cx < px0 ? px0 : cx > px1 ? px1 : cx;
    cy = cy < py0 ? py0 : cy > py1 ? py1 : cy;
    int maxR = cx - px0; if (px1 - cx > maxR) maxR = px1 - cx; if (cy - py0 > maxR) maxR = cy - py0; if (py1 - cy > maxR) maxR = py1 - cy;
    long n = 0;
    for (int r = 0; r <= maxR && n < maxN; r++) {
        if (r == 0) { MapgenGetChunk(cx, cy, 1); n++; continue; }
        int xa = cx - r > px0 ? cx - r : px0, xb = cx + r < px1 ? cx + r : px1;
        int ya = cy - r + 1 > py0 ? cy - r + 1 : py0, yb = cy + r - 1 < py1 ? cy + r - 1 : py1;
        if (cy - r >= py0) for (int x = xa; x <= xb && n < maxN; x++, n++) MapgenGetChunk(x, cy - r, 1);
        if (cy + r <= py1) for (int x = xa; x <= xb && n < maxN; x++, n++) MapgenGetChunk(x, cy + r, 1);
        if (cx - r >= px0) for (int y = ya; y <= yb && n < maxN; y++, n++) MapgenGetChunk(cx - r, y, 1);
        if (cx + r <= px1) for (int y = ya; y <= yb && n < maxN; y++, n++) MapgenGetChunk(cx + r, y, 1);
    }
}

/* Zeichnet die Kartenstücke um (xPos, yPos); der Held liegt normalerweise in der Bildmitte (960, 540) der 1920x1080-Ansicht.
 * overlay = 1: nur die obere Ebene (Torbögen, Baumkronen ...). Die Kanten werden auf ganze Pixel gerundet (keine Nähte). */
static void DrawMapLayer(double xPos, double yPos, int overlay) {
    int S = MapgenChunkSize();
    double x0 = xPos - gVX, y0 = yPos - gVY, x1 = x0 + gVW, y1 = y0 + gVH;
    if (!overlay) {
        if (!gMapKeepBG) FillRect(0, 0, renderWidth, renderHeight, 0x0E0C10);
        MapgenInterestAdd(xPos, yPos);
        double m = MapRenderDistance * 0.5;                              /* Vorladen */
        int px0 = (int)floor((x0 - m) / S), px1 = (int)floor((x1 + m) / S), py0 = (int)floor((y0 - m) / S), py1 = (int)floor((y1 + m) / S);
        if ((long)(px1 - px0 + 1) * (py1 - py0 + 1) <= gMapReqMax)
            for (int cy = py0; cy <= py1; cy++) for (int cx = px0; cx <= px1; cx++) MapgenGetChunk(cx, cy, 1);
        else MapRequestNearest(px0, px1, py0, py1, (int)floor(xPos / S), (int)floor(yPos / S), gMapReqMax);
    }
    int cx0 = (int)floor(x0 / S), cx1 = (int)floor(x1 / S), cy0 = (int)floor(y0 / S), cy1 = (int)floor(y1 / S);
    if ((long)(cx1 - cx0 + 1) * (cy1 - cy0 + 1) > 40000) return;         /* weit herausgezoomt: Kartenstücke wären kleiner als ein Pixel */
    for (int cy = cy0; cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++) {
        MapChunk *c = MapgenGetChunk(cx, cy, 0);
        if (!c || !c->uploaded) continue;
        int img = overlay ? c->texOverlay : c->texGround;
        if (img <= 0) continue;
        double wx = (double)cx * S, wy = (double)cy * S;
        int dx0 = (int)floor((wx - xPos + gVX) * scale + 0.5), dy0 = (int)floor((wy - yPos + gVY) * scale + 0.5);
        int dx1 = (int)floor((wx + S - xPos + gVX) * scale + 0.5), dy1 = (int)floor((wy + S - yPos + gVY) * scale + 0.5);
        DrawImage(img, dx0, dy0, dx1 - dx0, dy1 - dy0);
    }
}
static void DrawMap(double xPos, double yPos)     { DrawMapLayer(xPos, yPos, 0); }
static void DrawOverlay(double xPos, double yPos) { DrawMapLayer(xPos, yPos, 1); }

/* 1 = Wand / blockiert (auch außerhalb aller Karten und solange das Kartenstück noch nicht fertig ist), 0 = frei.
 * Einstellung "collision" = 0: es gibt keine Wände (alles ist frei). */
static int getMapCollision(int xPos, int yPos) { return CollisionOn() ? MapgenCollision(xPos, yPos) : 0; }

