/* Vorschau: erzeugt Layout + Chunks und schreibt PPM-Dateien.
 * Aufruf: mapgen_preview style variant seed out_prefix  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../mapgen.h"

static void WritePPM(const char *fn, const unsigned *g, const unsigned *o, int w, int h) {
    FILE *f = fopen(fn, "wb"); fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        unsigned c = g[i]; int r = c & 255, gg = (c >> 8) & 255, b = (c >> 16) & 255;
        if (o) { unsigned q = o[i]; double a = (q >> 24) / 255.0; r = (int)(r * (1 - a) + (q & 255) * a); gg = (int)(gg * (1 - a) + ((q >> 8) & 255) * a); b = (int)(b * (1 - a) + ((q >> 16) & 255) * a); }
        fputc(r, f); fputc(gg, f); fputc(b, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    int style = argc > 1 ? atoi(argv[1]) : 0, variant = argc > 2 ? atoi(argv[2]) : 0;
    unsigned seed = argc > 3 ? (unsigned)atoi(argv[3]) : 1;
    const char *pre = argc > 4 ? argv[4] : "/tmp/mg";
    LayoutConf c; memset(&c, 0, sizeof c);
    strcpy(c.name, "t"); c.style = style; c.seed = seed;
    c.width = style ? 32768 : 24576; c.height = 6144; c.spacing = 768; c.spineNodes = 60; c.branches = 20; c.branchMin = 2; c.branchMax = 6; c.monsters = 300; c.minibosses = 3; c.densityMul = 1; c.tourBranches = 0; c.plazas = 8;
    if (argc > 14) { c.width = atoi(argv[5]); c.height = atoi(argv[6]); c.spacing = atoi(argv[7]); c.spineNodes = atoi(argv[8]); c.branches = atoi(argv[9]); c.branchMin = atoi(argv[10]); c.branchMax = atoi(argv[11]); c.monsters = atoi(argv[12]); c.tourBranches = atoi(argv[13]); c.plazas = atoi(argv[14]); }
    clock_t t0 = clock();
    MapLayout *L = MapgenBuildLayout(&c);
    if (!L) { puts("layout failed"); return 1; }
    printf("layout %.2fs\n", (double)(clock() - t0) / CLOCKS_PER_SEC);
    MapgenRegister(0, L, style, 10);
    double sx, sy, dx, dy, len; const double *way; int nw, ns; const MgSpawn *sp;
    MapgenLayoutInfo(L, &sx, &sy, &dx, &dy, &way, &nw, &sp, &ns, &len);
    printf("start %.0f %.0f way %d spawn %d len %.0f\n", sx, sy, nw, ns, len);
    int S = 512;
    unsigned *g = malloc(S * S * 4 * 9), *o = malloc(S * S * 4 * 9), *gt = malloc(S * S * 4), *ot = malloc(S * S * 4);
    unsigned char *co = malloc(S * S);
    int ccx = (int)(sx / S), ccy = (int)((sy + (double)variant * MAP_GRID) / S);
    t0 = clock();
    int ho;
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        MapgenRenderChunk(0, variant, ccx - 1 + i, ccy - 1 + j, S, co, gt, ot, &ho);
        for (int y = 0; y < S; y++) { memcpy(g + (size_t)(j * S + y) * S * 3 + i * S, gt + (size_t)y * S, S * 4); memcpy(o + (size_t)(j * S + y) * S * 3 + i * S, ot + (size_t)y * S, S * 4); }
    }
    printf("9 chunks %.2fs\n", (double)(clock() - t0) / CLOCKS_PER_SEC);
    char fn[256]; snprintf(fn, sizeof fn, "%s_chunks.ppm", pre); WritePPM(fn, g, o, S * 3, S * 3);
    int step = c.width > 40000 ? 64 : 32, ow = c.width / step, oh = c.height / step;
    unsigned char *ov = malloc((size_t)ow * oh);
    MapgenOverview(0, step, ov, ow, oh);
    unsigned *img = malloc((size_t)ow * oh * 4);
    for (int i = 0; i < ow * oh; i++) img[i] = ov[i] ? 0xFFD0D0D0u : 0xFF304030u;
    for (int i = 0; i < nw; i++) { int x = (int)(way[i * 2] / step), y = (int)(way[i * 2 + 1] / step); if (x >= 0 && y >= 0 && x < ow && y < oh) img[y * ow + x] = 0xFF0000FFu; }
    for (int i = 0; i < ns; i++) { int x = (int)(sp[i].x / step), y = (int)(sp[i].y / step); if (x >= 0 && y >= 0 && x < ow && y < oh) img[y * ow + x] = sp[i].role == 2 ? 0xFFFF00FFu : sp[i].role == 1 ? 0xFF00FFFFu : 0xFF00A0FFu; }
    snprintf(fn, sizeof fn, "%s_overview.ppm", pre); WritePPM(fn, img, NULL, ow, oh);
    return 0;
}
