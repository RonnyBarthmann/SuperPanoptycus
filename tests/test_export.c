/* Test: kleine Karte in allen Ansichten als PNG ausgeben (Aufruf: test_export Ordner) */
#include <stdio.h>
#include <string.h>
#include "../mapgen.h"
#include "../export.h"
int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    LayoutConf c; memset(&c, 0, sizeof c);
    strcpy(c.name, "t"); c.style = 0; c.seed = 3; c.width = 8192; c.height = 6144; c.spacing = 768; c.spineNodes = 10; c.branches = 3; c.branchMin = 2; c.branchMax = 3; c.monsters = 40; c.minibosses = 1; c.densityMul = 1; c.tourBranches = 1; c.plazas = 2;
    MapLayout *L = MapgenBuildLayout(&c);
    if (!L) { puts("Layout fehlgeschlagen"); return 1; }
    MapgenRegister(15, L, 0, 10);
    for (int m = 0; m < EXP_MODES; m++) {
        char fn[300]; snprintf(fn, sizeof fn, "%s/mode%d.png", dir, m);
        int r = ExportMap(15, 2, m, fn, 0, NULL, NULL);
        printf("%s: %s -> %d\n", ExportModeNames[m], fn, r);
        if (r) return 1;
    }
    return 0;
}
