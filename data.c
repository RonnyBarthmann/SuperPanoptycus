/* Spieldaten: Skills, Monstertypen, Kartenvorlagen, Kapitel/Tempel/Ruinen.
 * (wird von game.c eingebunden) */

/* ================================================================== */
/* Skills                                                             */
/* ================================================================== */
/*  name, desc, cls, unlock, type, cd, n, visual, dur, buff, manaPct, mult, radius, angle, speed, pct */
#define SK_BUFF(nm, ds, cl, ul, cd, dur, bf, mana, pct) \
    { nm, ds, cl, ul, SKT_BUFF, cd, 0, 0, dur, bf, mana, 0, 0, 0, 0, pct }

static const SkillDef SkillDefs[CLASS_COUNT * SKILLS_PER_CLASS] = {
    /* ---- Ritter ---- */
    { "Schildhieb",    "Breiter Hieb vor dir",                 CLASS_Knight, 1,  SKT_CONE,   90, 0, 0, 0, 0,          4, 2.0, 160, 110, 0, 0 },
    { "Wirbelwind",    "Schlag in alle Richtungen",            CLASS_Knight, 5,  SKT_NOVA,  150, 0, 0, 0, 0,          8, 1.8, 190, 360, 0, 0 },
    { "Sturmangriff",  "Stürmt nach vorn und trifft alles",    CLASS_Knight, 12, SKT_DASH,  240, 0, 0, 0, 0,         10, 2.5, 400, 0, 0, 0 },
    SK_BUFF("Eiserne Haut", "+100% Rüstung", CLASS_Knight, 20, 900, 480, BUFF_ARMOR, 12, 100),
    SK_BUFF("Kriegsruf", "+50% Angriff", CLASS_Knight, 35, 1200, 600, BUFF_ATTACK, 15, 50),
    { "Erdbeben",      "Gewaltige Erschütterung",              CLASS_Knight, 55, SKT_NOVA,  600, 0, 0, 0, 0,         25, 4.0, 340, 360, 0, 0 },
    /* ---- Magier ---- (die ersten vier entsprechen den bisherigen Q/W/E/R-Skills) */
    { "Arkansalve",    "5 Geschosse im Fächer",                CLASS_Mage, 1,  SKT_FAN,     30, 5, PROJ_ARCANE, 0, 0, 10, 0.8, 0, 40, 10, 0 },
    { "Arkanring",     "36 Geschosse in alle Richtungen",      CLASS_Mage, 5,  SKT_CIRCLE,  60, 36, PROJ_ARCANE, 0, 0, 30, 0.6, 0, 360, 10, 0 },
    { "Arkanstrom",    "Dauerfeuer mit Streuung",              CLASS_Mage, 12, SKT_CHANNEL, 120, 20, PROJ_ARCANE, 60, 0, 15, 0.5, 0, 20, 10, 0 },
    { "Schrotflinte",  "49 Geschosse im weiten Fächer",        CLASS_Mage, 20, SKT_FAN,     90, 49, PROJ_ARCANE, 0, 0, 40, 0.5, 0, 48, 10, 0 },
    { "Blitzkette",    "Blitz springt auf 6 Gegner",           CLASS_Mage, 35, SKT_CHAIN,  180, 6, 0, 0, 0,          20, 3.0, 450, 0, 0, 0 },
    { "Meteorregen",   "Meteore schlagen im Umkreis ein",      CLASS_Mage, 55, SKT_RAIN,   480, 12, 0, 0, 0,         40, 4.0, 450, 0, 0, 0 },
    /* ---- Bogenschütze ---- */
    { "Pfeilfächer",   "5 Pfeile im Fächer",                   CLASS_Archer, 1,  SKT_FAN,     30, 5, PROJ_ARROW, 0, 0, 8, 0.8, 0, 40, 20, 0 },
    { "Pfeilkreis",    "36 Pfeile in alle Richtungen",         CLASS_Archer, 5,  SKT_CIRCLE,  60, 36, PROJ_ARROW, 0, 0, 25, 0.6, 0, 360, 20, 0 },
    { "Pfeilhagel",    "Dauerfeuer mit Streuung",              CLASS_Archer, 12, SKT_CHANNEL, 120, 20, PROJ_ARROW, 60, 0, 15, 0.5, 0, 20, 20, 0 },
    { "Schrotpfeil",   "49 Pfeile im weiten Fächer",           CLASS_Archer, 20, SKT_FAN,     90, 49, PROJ_ARROW, 0, 0, 40, 0.5, 0, 48, 20, 0 },
    { "Giftpfeile",    "3 Giftpfeile, Gift wirkt über Zeit",   CLASS_Archer, 35, SKT_FAN,    150, 3, PROJ_VENOM, 0, 0, 15, 1.0, 0, 16, 18, 60 },
    { "Pfeilregen",    "Pfeile prasseln im Umkreis nieder",    CLASS_Archer, 55, SKT_RAIN,   480, 14, 0, 0, 0,       40, 3.5, 480, 0, 0, 0 },
    /* ---- Krieger ---- */
    { "Wuchtschlag",   "Mächtiger Schlag vor dir",             CLASS_Warrior, 1,  SKT_CONE,  100, 0, 0, 0, 0,        5, 2.5, 180, 140, 0, 0 },
    { "Kreissäge",     "Wirbelt die Waffe im Kreis",           CLASS_Warrior, 5,  SKT_NOVA,  150, 0, 0, 0, 0,        8, 2.0, 210, 360, 0, 0 },
    { "Axtwurf",       "Durchschlagende Wurfaxt",              CLASS_Warrior, 12, SKT_FAN,   120, 1, PROJ_DAGGER, 0, 0, 8, 3.5, 0, 0, 16, 0 },
    SK_BUFF("Berserker", "+80% Angriff", CLASS_Warrior, 20, 900, 600, BUFF_ATTACK, 12, 80),
    { "Bodenstampfer", "Erschüttert alles in der Nähe",        CLASS_Warrior, 35, SKT_NOVA,  400, 0, 0, 0, 0,       20, 4.0, 320, 360, 0, 0 },
    SK_BUFF("Blutrausch", "+100% Angriffstempo", CLASS_Warrior, 55, 1200, 480, BUFF_ATKSPEED, 20, 100),
    /* ---- Assassine ---- */
    { "Dolchfächer",   "5 Wurfdolche im Fächer",               CLASS_Assassin, 1,  SKT_FAN,   40, 5, PROJ_DAGGER, 0, 0, 6, 0.9, 0, 30, 22, 0 },
    { "Schattenschritt","Blitzschneller Sprung durch Gegner",  CLASS_Assassin, 5,  SKT_DASH, 150, 0, 0, 0, 0,        8, 2.5, 340, 0, 0, 0 },
    { "Giftnebel",     "Vergiftet alle Gegner in der Nähe",    CLASS_Assassin, 12, SKT_POISON, 300, 0, 0, 0, 90,    12, 1.0, 240, 360, 0, 0 },
    { "Klingentanz",   "Schneller Rundumschlag",               CLASS_Assassin, 20, SKT_NOVA,   90, 0, 0, 0, 0,       6, 2.5, 130, 360, 0, 0 },
    SK_BUFF("Rauchbombe", "+60% Laufgeschwindigkeit", CLASS_Assassin, 35, 600, 400, BUFF_SPEED, 8, 60),
    { "Todesstoß",     "Gewaltiger Treffer auf ein Ziel",      CLASS_Assassin, 55, SKT_CHAIN, 240, 1, 0, 0, 0,      15, 8.0, 160, 0, 0, 0 },
    /* ---- Schamane ---- */
    { "Blitzschlag",   "Blitz auf bis zu 3 Gegner",            CLASS_Shaman, 1,  SKT_CHAIN,   80, 3, 0, 0, 0,        6, 1.5, 500, 0, 0, 0 },
    { "Giftwolke",     "Vergiftet Gegner im Umkreis",          CLASS_Shaman, 5,  SKT_POISON, 240, 0, 0, 0, 120,     12, 1.0, 270, 360, 0, 0 },
    { "Donnerruf",     "Blitze schlagen zufällig ein",         CLASS_Shaman, 12, SKT_RAIN,   300, 8, 0, 0, 0,       20, 2.5, 420, 0, 0, 0 },
    { "Geisterheilung","Heilt 25% des max. Lebens",            CLASS_Shaman, 20, SKT_HEAL,   600, 0, 0, 0, 0,       15, 0, 0, 0, 0, 25 },
    SK_BUFF("Sturmgeist", "+50% Angriffstempo", CLASS_Shaman, 35, 900, 500, BUFF_ATKSPEED, 15, 50),
    { "Gewitter",      "Dauerhafter Blitzhagel",               CLASS_Shaman, 55, SKT_RAIN,   600, 20, 0, 0, 0,      40, 2.5, 620, 0, 0, 0 },
    /* ---- Priester ---- */
    { "Heiliger Strahl","3 Lichtgeschosse",                    CLASS_Priest, 1,  SKT_FAN,     45, 3, PROJ_HOLY, 0, 0, 6, 1.2, 0, 20, 14, 0 },
    { "Heilung",       "Heilt 35% des max. Lebens",            CLASS_Priest, 5,  SKT_HEAL,   420, 0, 0, 0, 0,       12, 0, 0, 0, 0, 35 },
    { "Läuterung",     "Lichtnova um den Priester",            CLASS_Priest, 12, SKT_NOVA,   180, 0, 0, 0, 0,       12, 2.5, 260, 360, 0, 0 },
    SK_BUFF("Segen", "+80% Rüstung", CLASS_Priest, 20, 900, 600, BUFF_ARMOR, 12, 80),
    { "Himmelslicht",  "Lichtsäulen im Umkreis",               CLASS_Priest, 35, SKT_RAIN,   420, 6, 0, 0, 0,       25, 3.5, 420, 0, 0, 0 },
    { "Göttlicher Zorn","Gewaltige Lichtexplosion",            CLASS_Priest, 55, SKT_NOVA,   600, 0, 0, 0, 0,       35, 6.0, 420, 360, 0, 0 },
};

#define SKILL_ID(cls, i) ((cls) * SKILLS_PER_CLASS + (i))
#define SKILL_COUNT (CLASS_COUNT * SKILLS_PER_CLASS)

/* ================================================================== */
/* Monster-Typen (monsters.dat)                                      */
/* ================================================================== */

typedef struct { char name[24]; double hp, atk, speed, radius; int ranged; } MonsterInfo;
static MonsterInfo MonsterInfos[MONSTER_TYPES] = { { "-", 1, 1, 0, 32, 0 } };

static int LoadMonsterConf(const char *dir) {
    int before = confErrors;
    char path[256]; ConfDoc d;
    snprintf(path, sizeof path, "%s%smonsters.dat", dir, *dir ? "/" : "");
    if (!ConfLoad(&d, path)) { fprintf(stderr, "Fehler: %s nicht gefunden\n", path); return 1; }
    int n = ConfSectionCount(&d, "monster");
    if (n != MONSTER_TYPES - 1) ConfError(&d, 0, "es müssen genau %d [monster]-Abschnitte vorhanden sein (gefunden: %d)", MONSTER_TYPES - 1, n);
    for (int k = 0; k < MONSTER_TYPES - 1 && k < n; k++) {
        int s = ConfSection(&d, "monster", k);
        MonsterInfo *m = &MonsterInfos[k + 1];
        const char *nm = ConfStr(&d, s, "name", 1);
        snprintf(m->name, sizeof m->name, "%s", nm ? nm : "?");
        m->hp = ConfNum(&d, s, "hp"); m->atk = ConfNum(&d, s, "attack"); m->speed = ConfNum(&d, s, "speed");
        m->radius = ConfNum(&d, s, "radius"); m->ranged = (int)ConfNum(&d, s, "ranged");
    }
    ConfFree(&d);
    return confErrors - before;
}


/* ================================================================== */
/* Shop-Angebote (shop.dat)                                           */
/* ================================================================== */

enum { SHOPLIM_NONE = 0, SHOPLIM_DAILY, SHOPLIM_WEEKLY, SHOPLIM_MONTHLY, SHOPLIM_SAVEGAME };
#define MAX_OFFERS 128
typedef struct {
    char id[32], path[64], name[64], info[128], give[32];
    int amount, limKind, limN;
    long long cost;
} ShopOffer;
static ShopOffer ShopOffers[MAX_OFFERS];
static int ShopOfferCount = 0;

static int LoadShopConf(const char *dir) {
    int before = confErrors;
    char path[256]; ConfDoc d;
    snprintf(path, sizeof path, "%s%sshop.dat", dir, *dir ? "/" : "");
    ShopOfferCount = 0;
    if (!ConfLoad(&d, path)) { fprintf(stderr, "Fehler: %s nicht gefunden\n", path); return 1; }
    int n = ConfSectionCount(&d, "offer");
    for (int k = 0; k < n && k < MAX_OFFERS; k++) {
        int s = ConfSection(&d, "offer", k);
        ShopOffer *o = &ShopOffers[ShopOfferCount];
        memset(o, 0, sizeof *o);
        const char *v;
        v = ConfStr(&d, s, "id", 1);   snprintf(o->id, sizeof o->id, "%s", v ? v : "");
        v = ConfStr(&d, s, "path", 1); snprintf(o->path, sizeof o->path, "%s", v ? v : "");
        v = ConfStr(&d, s, "name", 1); snprintf(o->name, sizeof o->name, "%s", v ? v : "?");
        v = ConfStr(&d, s, "info", 0); snprintf(o->info, sizeof o->info, "%s", v ? v : "");
        v = ConfStr(&d, s, "give", 1); snprintf(o->give, sizeof o->give, "%s", v ? v : "");
        o->amount = (int)ConfNum(&d, s, "amount"); if (o->amount < 1) o->amount = 1;
        o->cost = (long long)ConfNum(&d, s, "cost");
        v = ConfStr(&d, s, "limit", 1);
        if (v) {
            /* kein sscanf: die UEFI-libc hat nur einen Platzhalter dafür */
            char w[16] = ""; int nn = 0, ln = 0, wl = 0;
            { int it = 0; const char *tv; ConfNext(&d, s, "limit", &it, &tv, &ln); }
            const char *p = v;
            while (*p == ' ' || *p == '\t') p++;
            while (*p && *p != ' ' && *p != '\t' && wl < 15) w[wl++] = *p++;
            w[wl] = 0;
            while (*p == ' ' || *p == '\t') p++;
            nn = atoi(p);
            if (!strcmp(w, "none")) o->limKind = SHOPLIM_NONE;
            else if (!strcmp(w, "daily")) o->limKind = SHOPLIM_DAILY;
            else if (!strcmp(w, "weekly")) o->limKind = SHOPLIM_WEEKLY;
            else if (!strcmp(w, "monthly")) o->limKind = SHOPLIM_MONTHLY;
            else if (!strcmp(w, "savegame")) o->limKind = SHOPLIM_SAVEGAME;
            else ConfError(&d, ln, "limit '%s' unbekannt (none|daily|weekly|monthly|savegame)", v);
            o->limN = nn;
            if (o->limKind != SHOPLIM_NONE && nn < 1) ConfError(&d, ln, "limit '%s': Anzahl fehlt", v);
        }
        if (!o->id[0] || !o->path[0]) { ConfError(&d, 0, "Angebot %d: id/path fehlt", k + 1); continue; }
        ShopOfferCount++;
    }
    ConfFree(&d);
    return confErrors - before;
}

/* ================================================================== */
/* Kartenvorlagen, Kapitel (maps.dat)                                 */
/* ================================================================== */

#define MAX_CHAPTERS 64

static Template  Templates[MAX_TEMPLATES];     /* je Layout */
static MapLayout *Layouts[MAX_TEMPLATES];
static int       LayoutStyle[MAX_TEMPLATES];
static char      LayoutNames[MAX_TEMPLATES][40];
static int       TemplateCount = 0;           /* Anzahl Layouts */

static StageDef Stages[MAX_STAGES];
static int      StageCount = 0;

static int  StoryChapters = 0, StoryMapsPerChapter = 0, TempleCount = 0, RuinsCount = 0;
static int  StoryLayout[MAX_TEMPLATES];        /* Layout-Nummern der Geschichts-Karten (Reihenfolge der Datei) */
static int  TempleLayout = -1, RuinsLayout = -1;
static char ChapterNames[MAX_CHAPTERS][40];
static char TempleNames[MAX_CHAPTERS][40];
static char RuinsNames[MAX_CHAPTERS][40];

/* Gestaltung (0-9) der k-ten von n Karten: gleichmäßig über die zehn Varianten verteilt */
static int VariantFor(int k, int n) {
    if (n <= 1) return 0;
    int v = (k * (MAPGEN_VARIANTS - 1) + (n - 1) / 2) / (n - 1);
    return v < 0 ? 0 : v > MAPGEN_VARIANTS - 1 ? MAPGEN_VARIANTS - 1 : v;
}

/* Weltposition (linke obere Ecke) der Karte einer Stage */
static double StageOX(const StageDef *S) { return (double)S->tmpl * MAP_GRID; }
static double StageOY(const StageDef *S) { return (double)S->variant * MAP_GRID; }

static void FreeLayouts(void) {
    for (int i = 0; i < MAX_TEMPLATES; i++) { if (Layouts[i]) MapgenFreeLayout(Layouts[i]); Layouts[i] = NULL; }
    for (int i = 0; i < MAX_TEMPLATES; i++) { free(Templates[i].cFirst); free(Templates[i].cNext); }
    memset(Templates, 0, sizeof Templates);
}

static int ParseLayout(ConfDoc *d, int sec, int idx) {
    LayoutConf c; memset(&c, 0, sizeof c);
    const char *nm = ConfStr(d, sec, "name", 1);
    snprintf(c.name, sizeof c.name, "%.39s", nm ? nm : "?");
    snprintf(LayoutNames[idx], sizeof LayoutNames[idx], "%s", c.name);
    const char *st = ConfStr(d, sec, "style", 1);
    if (st && !strcmp(st, "temple")) c.style = MAPSTYLE_TEMPLE;
    else if (st && !strcmp(st, "ruins")) c.style = MAPSTYLE_RUINS;
    else if (st && strcmp(st, "field")) ConfError(d, 0, "style: field, temple oder ruins (nicht '%s')", st);
    c.width = (int)ConfNum(d, sec, "width"); c.height = (int)ConfNum(d, sec, "height");
    c.seed = (unsigned)ConfNum(d, sec, "seed");
    c.spacing = (int)ConfNumOpt(d, sec, "spacing", 768);
    c.spineNodes = (int)ConfNumOpt(d, sec, "spine_nodes", 40);
    c.branches = (int)ConfNumOpt(d, sec, "branches", 20);
    c.branchMin = (int)ConfNumOpt(d, sec, "branch_min", 2);
    c.branchMax = (int)ConfNumOpt(d, sec, "branch_max", 6);
    c.monsters = (int)ConfNumOpt(d, sec, "monsters", 100);
    c.minibosses = (int)ConfNumOpt(d, sec, "minibosses", 2);
    c.secrets = (int)ConfNumOpt(d, sec, "secrets", 0);
    c.tourBranches = (int)ConfNumOpt(d, sec, "tour_branches", 0);
    c.plazas = (int)ConfNumOpt(d, sec, "plazas", 8);
    if (c.width > MAP_GRID - 512 || c.height > MAP_GRID - 512) { ConfError(d, 0, "Layout '%s': Karten dürfen höchstens %d Pixel groß sein", c.name, MAP_GRID - 512); return 0; }
    c.densityMul = cfg.monster_density;
    Layouts[idx] = MapgenBuildLayout(&c);
    if (!Layouts[idx]) { ConfError(d, 0, "Layout '%s' konnte nicht erzeugt werden (Breite mindestens 4096, Höhe mindestens 2048, spacing mindestens 512)", c.name); return 0; }
    LayoutStyle[idx] = c.style;
    MapgenRegister(idx, Layouts[idx], c.style, MAPGEN_VARIANTS);
    Template *t = &Templates[idx];
    double sdx, sdy;
    MapgenLayoutInfo(Layouts[idx], &t->startX, &t->startY, &sdx, &sdy, &t->way, &t->nWay, &t->spawn, &t->nSpawn, &t->pathLen);
    MapgenLayoutTree(Layouts[idx], &t->nNode, &t->nodeX, &t->nodeY, &t->par, &t->kind, &t->tour);
    MapgenLayoutGrid(Layouts[idx], &t->tiles, &t->tw, &t->th, &t->chestSpot, &t->nChestSpot);
    free(t->cFirst); free(t->cNext);
    t->cFirst = (int *)malloc(sizeof(int) * (size_t)t->nNode); t->cNext = (int *)malloc(sizeof(int) * (size_t)t->nNode);
    for (int i = 0; i < t->nNode; i++) t->cFirst[i] = t->cNext[i] = -1;
    for (int i = t->nNode - 1; i >= 1; i--) if (t->kind[i] == 0) { t->cNext[i] = t->cFirst[t->par[i]]; t->cFirst[t->par[i]] = i; }
    for (int i = t->nNode - 1; i >= 1; i--) if (t->kind[i] == 1) { t->cNext[i] = t->cFirst[t->par[i]]; t->cFirst[t->par[i]] = i; }
    t->angle = atan2(sdx, -sdy) * 180.0 / 3.14159265358979;     /* Blickrichtung (0 = nach oben, 90 = rechts) */
    return 1;
}

static int LoadMapsDat(const char *dir) {
    int before = confErrors;
    char path[256]; ConfDoc d;
    snprintf(path, sizeof path, "%s%smaps.dat", dir, *dir ? "/" : "");
    if (!ConfLoad(&d, path)) { fprintf(stderr, "Fehler: %s nicht gefunden\n", path); return 1; }
    FreeLayouts();
    StageCount = 0;

    TemplateCount = ConfSectionCount(&d, "layout");
    StoryChapters = ConfSectionCount(&d, "chapter");
    TempleCount = ConfSectionCount(&d, "temple");
    RuinsCount = ConfSectionCount(&d, "ruins");
    if (TemplateCount < 1 || TemplateCount > MAX_TEMPLATES) { ConfError(&d, 0, "Anzahl [layout]: %d (erlaubt 1 bis %d)", TemplateCount, MAX_TEMPLATES); ConfFree(&d); return confErrors - before; }
    if (StoryChapters < 1 || StoryChapters > MAX_CHAPTERS) { ConfError(&d, 0, "Anzahl [chapter]: %d (erlaubt 1 bis %d)", StoryChapters, MAX_CHAPTERS); StoryChapters = StoryChapters < 1 ? 1 : MAX_CHAPTERS; }
    if (TempleCount > MAX_CHAPTERS) TempleCount = MAX_CHAPTERS;
    if (RuinsCount > MAX_CHAPTERS) RuinsCount = MAX_CHAPTERS;
    StoryMapsPerChapter = 0; TempleLayout = RuinsLayout = -1;
    for (int m = 0; m < TemplateCount; m++) {
        if (!ParseLayout(&d, ConfSection(&d, "layout", m), m)) continue;
        if (LayoutStyle[m] == MAPSTYLE_FIELD) StoryLayout[StoryMapsPerChapter++] = m;
        else if (LayoutStyle[m] == MAPSTYLE_TEMPLE && TempleLayout < 0) TempleLayout = m;
        else if (LayoutStyle[m] == MAPSTYLE_RUINS && RuinsLayout < 0) RuinsLayout = m;
    }
    if (StoryMapsPerChapter < 1) { ConfError(&d, 0, "mindestens ein [layout] mit style = field wird gebraucht"); ConfFree(&d); return confErrors - before; }
    if (TempleCount && TempleLayout < 0) { ConfError(&d, 0, "[temple] braucht ein [layout] mit style = temple"); TempleCount = 0; }
    if (RuinsCount && RuinsLayout < 0) { ConfError(&d, 0, "[ruins] braucht ein [layout] mit style = ruins"); RuinsCount = 0; }
    if (StoryChapters * StoryMapsPerChapter + TempleCount + RuinsCount > MAX_STAGES) {
        ConfError(&d, 0, "zu viele Karten insgesamt (%d, max. %d)", StoryChapters * StoryMapsPerChapter + TempleCount + RuinsCount, MAX_STAGES);
        ConfFree(&d); return confErrors - before;
    }

    for (int c = 0; c < StoryChapters; c++) {
        int sec = ConfSection(&d, "chapter", c);
        const char *nm = ConfStr(&d, sec, "name", 1);
        snprintf(ChapterNames[c], sizeof ChapterNames[c], "%.39s", nm ? nm : "?");
        double lo = ConfNum(&d, sec, "level_first"), hi = ConfNum(&d, sec, "level_last");
        int party = (int)ConfNumOpt(&d, sec, "party", 1);
        if (party < 1 || party > 2) { ConfError(&d, 0, "Kapitel %d: party muss 1 oder 2 sein", c + 1); party = 1; }
        int variant = (int)ConfNumOpt(&d, sec, "variant", VariantFor(c, StoryChapters) + 1) - 1;
        if (variant < 0 || variant >= MAPGEN_VARIANTS) { ConfError(&d, 0, "Kapitel %d: variant muss 1 bis %d sein", c + 1, MAPGEN_VARIANTS); variant = 0; }
        for (int m = 0; m < StoryMapsPerChapter; m++) {
            StageDef *s = &Stages[StageCount];
            memset(s, 0, sizeof *s);
            s->kind = STAGE_STORY; s->chapter = c; s->index = m;
            double lv = StoryMapsPerChapter > 1 ? lo + (hi - lo) * m / (StoryMapsPerChapter - 1) : lo;
            s->level = (int)(lv + 0.5);
            if (s->level < 1) s->level = 1;
            if (s->level > 100) s->level = 100;
            s->tmpl = StoryLayout[m]; s->variant = variant;
            s->partyMax = party;
            s->hpMul = party > 1 ? cfg.party_hp_mul : 1.0;
            s->atkMul = 1.0; s->xpMul = 1.0;
            s->req = StageCount - 1;
            snprintf(s->name, sizeof s->name, "%d-%d %s", c + 1, m + 1, ChapterNames[c]);
            StageCount++;
        }
    }
    for (int kind = 0; kind < 2; kind++) {
        const char *sname = kind == 0 ? "temple" : "ruins";
        int cnt = kind == 0 ? TempleCount : RuinsCount;
        for (int k = 0; k < cnt; k++) {
            int sec = ConfSection(&d, sname, k);
            StageDef *s = &Stages[StageCount];
            memset(s, 0, sizeof *s);
            s->kind = kind == 0 ? STAGE_TEMPLE : STAGE_RUINS; s->chapter = k; s->index = 0;
            const char *nm = ConfStr(&d, sec, "name", 1);
            snprintf(s->name, sizeof s->name, "%.39s", nm ? nm : "?");
            snprintf(kind == 0 ? TempleNames[k] : RuinsNames[k], 40, "%.39s", s->name);
            s->tmpl = kind == 0 ? TempleLayout : RuinsLayout;
            int variant = (int)ConfNumOpt(&d, sec, "variant", VariantFor(k, cnt) + 1) - 1;
            if (variant < 0 || variant >= MAPGEN_VARIANTS) { ConfError(&d, 0, "%s %d: variant muss 1 bis %d sein", sname, k + 1, MAPGEN_VARIANTS); variant = 0; }
            s->variant = variant;
            s->level = (int)ConfNum(&d, sec, "level");
            if (s->level < 1) s->level = 1;
            if (s->level > 100) s->level = 100;
            int party = (int)ConfNumOpt(&d, sec, "party", 1);
            if (party < 1 || party > 2) party = 1;
            s->partyMax = party;
            double pm = party > 1 ? cfg.party_hp_mul : 1.0;
            s->hpMul = (kind == 0 ? cfg.temple_hp_mul : cfg.ruins_hp_mul) * pm;
            s->atkMul = kind == 0 ? cfg.temple_atk_mul : cfg.ruins_atk_mul;
            s->xpMul = kind == 0 ? cfg.temple_xp_mul : cfg.ruins_xp_mul;
            int after = (int)ConfNumOpt(&d, sec, "after_chapter", 0);
            s->req = (after >= 1 && after <= StoryChapters) ? (after - 1) * StoryMapsPerChapter + (StoryMapsPerChapter - 1) : -1;
            StageCount++;
        }
    }
    ConfFree(&d);
    return confErrors - before;
}

static const char *StageKindName(int kind) {
    return kind == STAGE_STORY ? "Geschichte" : (kind == STAGE_TEMPLE ? "Tempel (zähe Gegner)" : "Ruinen (starke Gegner)");
}
