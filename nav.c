/* ================================================================== */
/* Bewegung in der Seitenansicht: Wegfindung auf dem Kachelraster     */
/*                                                                    */
/* Knoten sind Kacheln, in denen eine Figur stehen oder klettern kann */
/* (Fußkachel). Kanten: laufen, klettern (Leiter/Seil), springen (bis */
/* zwei Kacheln hoch und weit) und fallen (Kante, Plattform). Eine    */
/* Figur führt immer genau eine Kante aus (Mover); ist sie fertig,    */
/* wird der nächste Schritt neu bestimmt. Dadurch hängt nichts fest.  */
/* ================================================================== */

enum { MV_NONE = 0, MV_WALK, MV_CLIMB, MV_JUMP, MV_FALL };
#define NAV_WALK_ONLY_CLIMB 0           /* Unhold: laufen + klettern */
#define NAV_ALL             1           /* Helden: zusätzlich springen + fallen */
#define HERO_HH             ((double)MG_HERO_HH)

static inline int NvTile(const Template *T, int x, int y) { return x < 0 || y < 0 || x >= T->tw || y >= T->th ? MT_SOLID : T->tiles[(size_t)y * T->tw + x]; }
static inline int NvFree(const Template *T, int x, int y) { return NvTile(T, x, y) != MT_SOLID; }
static inline int NvClimb(const Template *T, int x, int y) { int t = NvTile(T, x, y); return t == MT_LADDER || t == MT_ROPE; }
static inline int NvSupport(const Template *T, int x, int y) { int t = NvTile(T, x, y); return t == MT_SOLID || t == MT_PLATFORM || t == MT_LADDER || t == MT_ROPE; }
/* kann eine Figur mit der Fußkachel (x,y) dort stehen oder hängen? */
static inline int NvStable(const Template *T, int x, int y) { return NvFree(T, x, y) && (NvClimb(T, x, y) || (NvFree(T, x, y - 1) && NvSupport(T, x, y + 1))); }

/* nächste standfeste Kachel zu einem Punkt (Füße bei fx,fy in kartenlokalen Pixeln); -1 = keine */
static int NvSnap(const Template *T, double fx, double fy) {
    int x = (int)floor(fx / MG_TILE), y = (int)floor((fy - 1.0) / MG_TILE);
    static const int dx[9] = { 0, -1, 1, -2, 2, -3, 3, -4, 4 };
    for (int k = 0; k < 9; k++) {
        int cx = x + dx[k];
        for (int cy = y; cy < y + 14 && NvFree(T, cx, cy); cy++) if (NvStable(T, cx, cy)) return cy * T->tw + cx;
    }
    for (int k = 0; k < 9; k++) for (int u = 1; u < 6; u++) if (NvStable(T, x + dx[k], y - u)) return (y - u) * T->tw + x + dx[k];
    return -1;
}

/* Nachbarn einer Kachel; Rückgabe Anzahl */
static int NvNeighbors(const Template *T, int node, int mode, int *to, int *cost) {
    int x = node % T->tw, y = node / T->tw, n = 0;
#define NV_ADD(xx, yy, c) do { to[n] = (yy) * T->tw + (xx); cost[n] = (c); n++; } while (0)
    int climbHere = NvClimb(T, x, y);
    for (int s = -1; s <= 1; s += 2) {
        int nx = x + s;
        if (NvStable(T, nx, y)) NV_ADD(nx, y, 2);
        else if (mode == NAV_ALL && NvFree(T, nx, y) && NvFree(T, nx, y - 1)) {      /* über die Kante fallen */
            for (int yy = y + 1; yy < y + 40 && NvFree(T, nx, yy); yy++)
                if (NvStable(T, nx, yy)) { NV_ADD(nx, yy, 3 + (yy - y)); break; }
        }
    }
    if (climbHere && NvStable(T, x, y - 1)) NV_ADD(x, y - 1, 3);                     /* hochklettern */
    if (NvClimb(T, x, y + 1)) NV_ADD(x, y + 1, 3);                                   /* hinunterklettern */
    else if (climbHere && NvStable(T, x, y + 1)) NV_ADD(x, y + 1, 3);
    if (mode != NAV_ALL) return n;
    if (NvTile(T, x, y + 1) == MT_PLATFORM)                                          /* durch die Plattform fallen lassen */
        for (int yy = y + 2; yy < y + 40 && NvFree(T, x, yy); yy++)
            if (NvStable(T, x, yy)) { NV_ADD(x, yy, 4 + (yy - y)); break; }
    for (int h = 1; h <= 2; h++) {                                                   /* springen */
        int top = y - h, clear = 1;
        for (int yy = y - 1; yy >= top - 1; yy--) if (!NvFree(T, x, yy)) clear = 0;
        if (!clear) break;
        if (NvStable(T, x, top) && !NvClimb(T, x, top - 0) && !climbHere) NV_ADD(x, top, 6 + h);
        for (int s = -1; s <= 1; s += 2)
            for (int d = 1; d <= 2; d++) {
                int xx = x + s * d;
                if (!NvFree(T, xx, top) || !NvFree(T, xx, top - 1)) break;
                if (NvStable(T, xx, top)) NV_ADD(xx, top, 5 + h + d * 2);
            }
    }
#undef NV_ADD
    return n;
}

/* Dijkstra ab "from" bis zu einem Ziel: entweder die Kachel goal oder (goal < 0) die erste Kachel aus targets.
 * Rückgabe: erreichtes Ziel oder -1; *first = erster Schritt dorthin (= from, wenn schon dort). */
#define NV_MAXCOST 32                   /* größte Kantenkosten + 1 (Bucket-Warteschlange) */
static int *nvDist, *nvFirst, *nvStamp, *nvNext, nvCap, nvGen;
static int NvSearch(const Template *T, int from, int goal, const int *targets, int nTargets, int mode, int maxCost, int *first, int *outCost) {
    int size = T->tw * T->th;
    if (from < 0 || from >= size) return -1;
    if (size > nvCap) {
        nvCap = size;
        nvDist = (int *)realloc(nvDist, sizeof(int) * (size_t)size); nvFirst = (int *)realloc(nvFirst, sizeof(int) * (size_t)size);
        nvStamp = (int *)realloc(nvStamp, sizeof(int) * (size_t)size); nvNext = (int *)realloc(nvNext, sizeof(int) * (size_t)size * 2);
        memset(nvStamp, 0, sizeof(int) * (size_t)size); nvGen = 0;
    }
    nvGen += 2;
    /* Bucket-Einträge: ein Knoten kann mehrfach verbessert werden, daher eigener Eintragsspeicher */
    static int *qNode, *qLink, qCap;
    int qn = 0, head[NV_MAXCOST];
    for (int i = 0; i < NV_MAXCOST; i++) head[i] = -1;
#define NV_PUSH(node, d) do { if (qn >= qCap) { qCap = qCap ? qCap * 2 : 4096; qNode = (int *)realloc(qNode, sizeof(int) * (size_t)qCap); qLink = (int *)realloc(qLink, sizeof(int) * (size_t)qCap); } \
        qNode[qn] = (node); qLink[qn] = head[(d) % NV_MAXCOST]; head[(d) % NV_MAXCOST] = qn++; pending++; } while (0)
    int pending = 0;
    nvStamp[from] = nvGen; nvDist[from] = 0; nvFirst[from] = from;
    NV_PUSH(from, 0);
    for (int d = 0; pending > 0 && d <= maxCost; d++) {
        while (head[d % NV_MAXCOST] >= 0) {
            int e = head[d % NV_MAXCOST]; head[d % NV_MAXCOST] = qLink[e]; pending--;
            int node = qNode[e];
            if (nvDist[node] != d || nvStamp[node] == nvGen + 1) continue;
            nvStamp[node] = nvGen + 1;
            int hit = node == goal;
            for (int k = 0; k < nTargets && !hit; k++) if (targets[k] == node) hit = 1;
            if (hit) { if (first) *first = nvFirst[node]; if (outCost) *outCost = d; return node; }
            int to[24], co[24], n = NvNeighbors(T, node, mode, to, co);
            for (int i = 0; i < n; i++) {
                int t = to[i], c = co[i] < NV_MAXCOST ? co[i] : NV_MAXCOST - 1, nd = d + c;
                if (nvStamp[t] == nvGen + 1) continue;
                if (nvStamp[t] != nvGen || nd < nvDist[t]) {
                    nvStamp[t] = nvGen; nvDist[t] = nd; nvFirst[t] = node == from ? t : nvFirst[node];
                    NV_PUSH(t, nd);
                }
            }
        }
    }
#undef NV_PUSH
    return -1;
}

static int MoverAirborne(const Mover *mv) { return mv->type == MV_JUMP || mv->type == MV_FALL; }

/* laufende Kante weiterführen; (x, fy) = Mitte/Füße in Weltpixeln */
static void MoverAdvance(Mover *mv, double *x, double *fy, double speed) {
    if (mv->type == MV_NONE) return;
    double dx = mv->ex - mv->sx, dy = mv->ey - mv->sy;
    if (mv->type == MV_WALK || mv->type == MV_CLIMB) {
        double sp = mv->type == MV_CLIMB ? speed * 0.75 : speed;
        double rx = mv->ex - *x, ry = mv->ey - *fy, d = sqrt(rx * rx + ry * ry);
        if (d <= sp) { *x = mv->ex; *fy = mv->ey; mv->type = MV_NONE; }
        else { *x += rx / d * sp; *fy += ry / d * sp; }
        return;
    }
    mv->u += 1.0 / mv->dur;
    double u = mv->u >= 1.0 ? 1.0 : mv->u;
    if (mv->type == MV_JUMP) {
        double ux = u * 1.15 - 0.15, rise = u * 1.5 > 1.0 ? 1.0 : u * 1.5;
        *x = mv->sx + dx * (ux < 0 ? 0 : ux);
        *fy = mv->sy + dy * rise - 30.0 * sin(u * 3.14159265358979);
    } else {
        double ux = u * 2.5 > 1.0 ? 1.0 : u * 2.5;
        *x = mv->sx + dx * ux;
        *fy = mv->sy + dy * u * u;
    }
    if (mv->u >= 1.0) { *x = mv->ex; *fy = mv->ey; mv->type = MV_NONE; }
}

static void MoverStart(Mover *mv, const Template *T, double ox, double oy, int from, int to, double x, double fy, double speed) {
    int fx = from % T->tw, fyy = from / T->tw, tx = to % T->tw, ty = to / T->tw;
    mv->sx = x; mv->sy = fy;
    mv->ex = ox + (tx + 0.5) * MG_TILE; mv->ey = oy + (ty + 1) * MG_TILE;
    mv->u = 0;
    if (ty == fyy) mv->type = MV_WALK;
    else if (tx == fx && abs(ty - fyy) == 1 && (NvClimb(T, fx, fyy) || NvClimb(T, tx, ty))) mv->type = MV_CLIMB;
    else if (ty < fyy) {
        mv->type = MV_JUMP;
        double len = fabs(mv->ex - x) + fabs(mv->ey - fy);
        mv->dur = len / (speed > 1 ? speed : 1) * 0.9; if (mv->dur < 22) mv->dur = 22; if (mv->dur > 60) mv->dur = 60;
    } else {
        mv->type = MV_FALL;
        mv->dur = sqrt(2.0 * (mv->ey - fy > 1 ? mv->ey - fy : 1) / 1.1); if (mv->dur < 14) mv->dur = 14;
    }
}

/* bewegt eine Figur einen Schritt in Richtung der Füße (gx, gfy). Rückgabe 1 = bewegt */
static int NavMove(const Template *T, double ox, double oy, Mover *mv, double *x, double *fy, double gx, double gfy, double speed, int mode, int maxCost) {
    if (mv->type != MV_NONE) {
        if (MoverAirborne(mv)) { MoverAdvance(mv, x, fy, speed); return 1; }
    }
    int goal = NvSnap(T, gx - ox, gfy - oy);
    if (goal < 0) { mv->type = MV_NONE; return 0; }
    if (mv->type != MV_NONE && goal == mv->goal) { MoverAdvance(mv, x, fy, speed); return 1; }
    mv->type = MV_NONE; mv->goal = goal;
    int cur = NvSnap(T, *x - ox, *fy - oy), first = -1;
    if (cur < 0) return 0;
    if (NvSearch(T, cur, goal, NULL, 0, mode, maxCost, &first, NULL) < 0) return 0;
    if (first == cur) {                                             /* Zielkachel erreicht: innerhalb davon genau hingehen */
        int tx = cur % T->tw, ty = cur / T->tw;
        double cx = ox + (tx + 0.5) * MG_TILE, cyy = oy + (ty + 1) * MG_TILE;
        double want = gx < cx - 30 ? cx - 30 : gx > cx + 30 ? cx + 30 : gx;
        if (fabs(want - *x) < 2.0 && fabs(cyy - *fy) < 2.0) return 0;
        mv->sx = *x; mv->sy = *fy; mv->ex = want; mv->ey = cyy; mv->type = MV_WALK; mv->u = 0;
    } else MoverStart(mv, T, ox, oy, cur, first, *x, *fy, speed);
    MoverAdvance(mv, x, fy, speed);
    return 1;
}
