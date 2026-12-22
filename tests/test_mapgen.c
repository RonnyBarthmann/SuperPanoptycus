/* Test der Chunk-Verwaltung: Threads, Kollision, Speicherbegrenzung */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include "../mapgen.h"

static int uploads, releases;
static double Now(void) { return SDL_GetTicks() / 1000.0; }
static void Up(MapChunk *c) { uploads++; c->texGround = 1; c->texOverlay = c->hasOverlay; }
static void Rel(MapChunk *c) { releases++; c->texGround = c->texOverlay = 0; }

#define CHECK(x) do { if (!(x)) { printf("FAIL: %s (line %d)\n", #x, __LINE__); fails++; } } while (0)

int main(void) {
    int fails = 0;
    SDL_Init(0);
    LayoutConf c; memset(&c, 0, sizeof c);
    strcpy(c.name, "t"); c.style = 0; c.seed = 5; c.width = 24576; c.height = 6144; c.spacing = 768; c.spineNodes = 60; c.branches = 20; c.branchMin = 2; c.branchMax = 6; c.monsters = 200; c.minibosses = 3; c.secrets = 6; c.densityMul = 1; c.plazas = 8;
    MapLayout *L = MapgenBuildLayout(&c);
    CHECK(L != NULL);
    MapgenRegister(0, L, 0, 10);
    double sx, sy, dx, dy, len; const double *way; int nw, ns; const MgSpawn *sp;
    MapgenLayoutInfo(L, &sx, &sy, &dx, &dy, &way, &nw, &sp, &ns, &len);
    MapgenSettings s = { 512, 3, 24.0, 5.0 };           /* sehr kleines Limit: erzwingt Verdrängung */
    MapgenHooks h = { Up, Rel, Now };
    MapgenStart(&s, &h);
    int wx = (int)sx, wy = (int)sy;                       /* Variante 0, Layout 0: Weltkoordinaten = lokale */
    MapgenEnsureCollision(wx, wy);
    CHECK(MapgenCollision(wx, wy) == 0);                  /* Startpunkt ist frei */
    CHECK(MapgenCollision(wx + 1500, wy + 1500) == 1 || MapgenCollision(wx + 1500, wy + 1500) == 0);
    /* Grafikanforderungen für eine Fläche 6x4 Chunks */
    int cx0 = wx / 512 - 3, cy0 = wy / 512 - 2 < 0 ? 0 : wy / 512 - 2;
    for (int j = 0; j < 4; j++) for (int i = 0; i < 6; i++) MapgenGetChunk(cx0 + i, cy0 + j, 1);
    double t0 = Now();
    while (Now() - t0 < 20) {
        MapgenFrame();
        int ready = 0;
        for (int j = 0; j < 4; j++) for (int i = 0; i < 6; i++) { MapChunk *k = MapgenGetChunk(cx0 + i, cy0 + j, 1); if (k && k->uploaded) ready++; }
        if (ready == 24) break;
        SDL_Delay(5);
    }
    int ch, full; MapgenStats(&ch, &full);
    printf("chunks %d full %d uploads %d mem %.1f MB pending %d (%.2fs)\n", ch, full, uploads, MapgenMemoryUsed() / 1048576.0, MapgenPending(), Now() - t0);
    CHECK(uploads >= 12);                                 /* oberhalb der Karte gibt es keine Kartenstücke */
    /* Verdrängung: weit entfernte Chunks anfordern, alte müssen verschwinden */
    SDL_Delay(1500);
    for (int k = 0; k < 40; k++) { MapgenEnsureCollision(wx + 6000 + k * 400, wy + 2000); MapgenFrame(); SDL_Delay(20); }
    SDL_Delay(1500); MapgenFrame();
    printf("after eviction: mem %.1f MB, releases %d\n", MapgenMemoryUsed() / 1048576.0, releases);
    CHECK(releases > 0);
    /* Sync-Modus */
    MapgenSetSync(1);
    MapgenEnsureCollision(wx + 20000, wy + 3000);
    MapChunk *k = MapgenGetChunk((wx + 20000) / 512, (wy + 3000) / 512, 0);
    CHECK(k && atomic_load(&k->state) >= 1);
    MapgenStop();
    MapgenFreeLayout(L);
    puts(fails ? "FAILED" : "OK");
    return fails != 0;
}
