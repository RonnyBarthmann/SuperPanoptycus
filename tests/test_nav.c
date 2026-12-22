/* Prüft alle Layouts aus data/maps.dat auf Begehbarkeit: Jeder Wegpunkt, Monsterplatz und jede Kiste muss vom Start aus
 * erreichbar sein, und von jeder erreichbaren Stelle muss ein Held zum Start zurückkommen (keine Sackgassen ohne Rückweg).
 * Aufruf: make test-nav */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core.h"
#include "../nav.c"

static int Value(const char *line, const char *key, int *out) {
    size_t n = strlen(key);
    if (strncmp(line, key, n) || (line[n] != ' ' && line[n] != '=')) return 0;
    const char *eq = strchr(line, '=');
    if (!eq) return 0;
    *out = atoi(eq + 1);
    return 1;
}

static int Check(const LayoutConf *c) {
    MapLayout *L = MapgenBuildLayout(c);
    if (!L) { printf("%s: FEHLER, nicht erzeugbar\n", c->name); return 1; }
    Template T; memset(&T, 0, sizeof T);
    const MgSpawn *sp; const MgChest *ch; int ns, nc, nw, nN, tour; const double *way, *nx, *ny; const int *par, *kind;
    double sx, sy, dx, dy, len;
    MapgenLayoutGrid(L, &T.tiles, &T.tw, &T.th, &ch, &nc);
    MapgenLayoutInfo(L, &sx, &sy, &dx, &dy, &way, &nw, &sp, &ns, &len);
    MapgenLayoutTree(L, &nN, &nx, &ny, &par, &kind, &tour);
    int size = T.tw * T.th, start = NvSnap(&T, sx, sy + HERO_HH);
    unsigned char *fw = calloc((size_t)size, 1), *bw = calloc((size_t)size, 1);
    int *queue = malloc(sizeof(int) * (size_t)size), qh = 0, qt = 0;
    fw[start] = 1; queue[qt++] = start;
    while (qh < qt) {
        int to[24], co[24], v = queue[qh++], n = NvNeighbors(&T, v, NAV_ALL, to, co);
        for (int i = 0; i < n; i++) if (!fw[to[i]]) { fw[to[i]] = 1; queue[qt++] = to[i]; }
    }
    /* rückwärts: wiederholen, bis sich nichts mehr ändert */
    bw[start] = 1;
    for (int changed = 1; changed; ) {
        changed = 0;
        for (int k = qt - 1; k >= 0; k--) {
            int to[24], co[24], v = queue[k];
            if (bw[v]) continue;
            int n = NvNeighbors(&T, v, NAV_ALL, to, co);
            for (int i = 0; i < n; i++) if (bw[to[i]]) { bw[v] = 1; changed = 1; break; }
        }
    }
    int noReturn = 0, badNode = 0, badSpawn = 0, badChest = 0;
    for (int k = 0; k < qt; k++) if (!bw[queue[k]]) noReturn++;
    for (int i = 0; i < nN; i++) { int t = NvSnap(&T, nx[i], ny[i] + HERO_HH); if (t < 0 || !fw[t]) badNode++; }
    for (int i = 0; i < ns; i++) { int t = NvSnap(&T, sp[i].x, sp[i].y); if (t < 0 || !fw[t]) badSpawn++; }
    for (int i = 0; i < nc; i++) { int t = NvSnap(&T, ch[i].x, ch[i].y); if (t < 0 || !fw[t]) badChest++; }
    printf("%-28s %4dx%-4d Räume %4d  Monster %4d  Kistenplätze %4d  Weg %6.0f m | ohne Rückweg %d, unerreichbar: Wegpunkte %d, Monster %d, Kisten %d\n",
           c->name, T.tw, T.th, nN, ns, nc, len / 100.0, noReturn, badNode, badSpawn, badChest);
    free(fw); free(bw); free(queue);
    MapgenFreeLayout(L);
    return noReturn || badNode || badSpawn || badChest;
}

int main(void) {
    FILE *f = fopen("data/maps.dat", "r");
    if (!f) { puts("data/maps.dat fehlt"); return 1; }
    char line[256];
    LayoutConf c; int in = 0, fails = 0, v;
    memset(&c, 0, sizeof c);
    for (;;) {
        char *got = fgets(line, sizeof line, f);
        if (!got || line[0] == '[') {
            if (in) { c.densityMul = 1; fails += Check(&c); }
            if (!got) break;
            in = !strncmp(line, "[layout]", 8);
            memset(&c, 0, sizeof c);
            continue;
        }
        if (!in) continue;
        if (!strncmp(line, "name", 4) && strchr(line, '=')) { sscanf(strchr(line, '=') + 1, " %39[^\r\n#]", c.name); }
        else if (!strncmp(line, "style", 5)) c.style = strstr(line, "temple") ? MAPSTYLE_TEMPLE : strstr(line, "ruins") ? MAPSTYLE_RUINS : MAPSTYLE_FIELD;
        else if (Value(line, "width", &v)) c.width = v;
        else if (Value(line, "height", &v)) c.height = v;
        else if (Value(line, "seed", &v)) c.seed = (unsigned)v;
        else if (Value(line, "spacing", &v)) c.spacing = v;
        else if (Value(line, "spine_nodes", &v)) c.spineNodes = v;
        else if (Value(line, "branches", &v)) c.branches = v;
        else if (Value(line, "branch_min", &v)) c.branchMin = v;
        else if (Value(line, "branch_max", &v)) c.branchMax = v;
        else if (Value(line, "monsters", &v)) c.monsters = v;
        else if (Value(line, "minibosses", &v)) c.minibosses = v;
        else if (Value(line, "secrets", &v)) c.secrets = v;
        else if (Value(line, "tour_branches", &v)) c.tourBranches = v;
        else if (Value(line, "plazas", &v)) c.plazas = v;
    }
    fclose(f);
    puts(fails ? "FEHLER" : "OK");
    return fails != 0;
}
