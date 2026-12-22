#define _POSIX_C_SOURCE 200809L
#include "config.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int confErrors = 0;

/* ================================================================== */
/* Generischer Parser                                                 */
/* ================================================================== */

void ConfError(const ConfDoc *d, int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "%s:%d: ", d ? d->path : "?", line);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr);
    confErrors++;
}

static char *Trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

#ifdef __ANDROID__
#include <SDL.h>
/* Dateien im APK (assets/) sind keine normalen Dateien: per SDL_RWops komplett lesen und als FILE* bereitstellen */
static FILE *OpenApkAsset(const char *path) {
    SDL_RWops *rw = SDL_RWFromFile(path, "rb");
    if (!rw) return NULL;
    Sint64 n = SDL_RWsize(rw);
    if (n < 0) { SDL_RWclose(rw); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { SDL_RWclose(rw); return NULL; }
    size_t got = SDL_RWread(rw, buf, 1, (size_t)n);
    SDL_RWclose(rw);
    FILE *f = fmemopen(buf, got, "r");         /* buf bleibt bewusst bestehen (kleine Dateien, einmal beim Start) */
    if (!f) free(buf);
    return f;
}
#endif

int ConfLoad(ConfDoc *d, const char *path) {
    memset(d, 0, sizeof *d);
    snprintf(d->path, sizeof d->path, "%s", path);
    FILE *f = fopen(path, "r");
#ifdef __ANDROID__
    if (!f) f = OpenApkAsset(path);
#endif
    if (!f) return 0;
    char line[4096];
    int ln = 0, sec = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *p = line;
        char *hash = strchr(p, '#');
        if (hash) *hash = 0;
        p = Trim(p);
        if (!*p) continue;
        if (*p == '[') {
            char *end = strchr(p, ']');
            if (!end) { ConfError(d, ln, "']' fehlt"); continue; }
            *end = 0;
            if (d->nsec + 1 >= 256) { ConfError(d, ln, "zu viele Abschnitte"); continue; }
            sec = ++d->nsec;
            snprintf(d->secName[sec], sizeof d->secName[sec], "%s", Trim(p + 1));
            continue;
        }
        char *eq = strchr(p, '=');
        if (!eq) { ConfError(d, ln, "Zeile ohne '=' ignoriert: %s", p); continue; }
        *eq = 0;
        char *key = Trim(p), *val = Trim(eq + 1);
        if (d->n >= d->cap) {
            d->cap = d->cap ? d->cap * 2 : 256;
            d->e = realloc(d->e, (size_t)d->cap * sizeof *d->e);
            if (!d->e) { fclose(f); return 0; }
        }
        ConfEntry *e = &d->e[d->n++];
        e->sec = sec; e->line = ln;
        snprintf(e->key, sizeof e->key, "%s", key);
        e->val = strdup(val);
    }
    fclose(f);
    return 1;
}

void ConfFree(ConfDoc *d) {
    for (int i = 0; i < d->n; i++) free(d->e[i].val);
    free(d->e);
    memset(d, 0, sizeof *d);
}

int ConfSectionCount(const ConfDoc *d, const char *name) {
    int c = 0;
    for (int s = 1; s <= d->nsec; s++) if (!strcmp(d->secName[s], name)) c++;
    return c;
}
int ConfSection(const ConfDoc *d, const char *name, int k) {
    for (int s = 1; s <= d->nsec; s++) if (!strcmp(d->secName[s], name) && k-- == 0) return s;
    return -1;
}

int ConfNext(const ConfDoc *d, int sec, const char *key, int *iter, const char **val, int *line) {
    for (int i = *iter; i < d->n; i++)
        if (d->e[i].sec == sec && !strcmp(d->e[i].key, key)) { *iter = i + 1; *val = d->e[i].val; if (line) *line = d->e[i].line; return 1; }
    *iter = d->n;
    return 0;
}

const char *ConfStr(ConfDoc *d, int sec, const char *key, int required) {
    int it = 0; const char *v;
    if (ConfNext(d, sec, key, &it, &v, NULL)) return v;
    if (required) ConfError(d, 0, "Pflichtwert '%s' fehlt%s%s", key, sec > 0 ? " im Abschnitt " : "", sec > 0 ? d->secName[sec] : "");
    return NULL;
}

int ConfParseNums(const char *s, double *out, int max) {
    int n = 0;
    while (*s && n < max) {
        while (*s == ' ' || *s == '\t' || *s == ',') s++;
        if (!*s) break;
        char *end;
        double v = strtod(s, &end);
        if (end == s) return -1;
        out[n++] = v;
        s = end;
    }
    return n;
}

int ConfNums(ConfDoc *d, int sec, const char *key, double *out, int max, int required) {
    const char *v = ConfStr(d, sec, key, required);
    if (!v) return 0;
    int n = ConfParseNums(v, out, max);
    if (n < 0) { ConfError(d, 0, "'%s': ungültige Zahl in '%s'", key, v); return 0; }
    return n;
}

double ConfNum(ConfDoc *d, int sec, const char *key) {
    const char *v = ConfStr(d, sec, key, 1);
    if (!v) return 0;
    char *end; double x = strtod(v, &end);
    if (end == v) { ConfError(d, 0, "'%s': keine Zahl: '%s'", key, v); return 0; }
    return x;
}
double ConfNumOpt(ConfDoc *d, int sec, const char *key, double def) {
    const char *v = ConfStr(d, sec, key, 0);
    if (!v) return def;
    char *end; double x = strtod(v, &end);
    return end == v ? def : x;
}

/* ================================================================== */
/* Pfade                                                              */
/* ================================================================== */

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir((p), 0755)
#endif

static char pathConf[600] = DATA_DIR "/superpanoptycus.conf";
static char pathSave[600] = DATA_DIR "/superpanoptycus.dat";

static void MakeDirs(const char *file) {              /* legt alle Ordner des Dateipfads an */
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s", file);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/' || *p == '\\') { char c = *p; *p = 0; MKDIR(tmp); *p = c; }
}

void PathsInit(int local) {
#ifdef __ANDROID__
    /* App-eigener Speicher (ohne Berechtigungen): Einstellungen und Spielstand */
    {
        const char *base = SDL_AndroidGetInternalStoragePath();
        if (base && *base) {
            snprintf(pathConf, sizeof pathConf, "%s/superpanoptycus.conf", base);
            snprintf(pathSave, sizeof pathSave, "%s/superpanoptycus.dat", base);
        }
        return;
    }
#endif
    if (!local) {
#ifdef _WIN32
        const char *base = getenv("APPDATA");
        if (base && *base) {
            snprintf(pathConf, sizeof pathConf, "%s/superpanoptycus/superpanoptycus.conf", base);
            snprintf(pathSave, sizeof pathSave, "%s/superpanoptycus/superpanoptycus.dat", base);
        }
#else
        const char *home = getenv("HOME"), *xc = getenv("XDG_CONFIG_HOME"), *xd = getenv("XDG_DATA_HOME");
        if (xc && *xc) snprintf(pathConf, sizeof pathConf, "%s/superpanoptycus/superpanoptycus.conf", xc);
        else if (home && *home) snprintf(pathConf, sizeof pathConf, "%s/.config/superpanoptycus/superpanoptycus.conf", home);
        if (xd && *xd) snprintf(pathSave, sizeof pathSave, "%s/superpanoptycus/superpanoptycus.dat", xd);
        else if (home && *home) snprintf(pathSave, sizeof pathSave, "%s/.local/share/superpanoptycus/superpanoptycus.dat", home);
#endif
    }
    /* sonst bleibt data/superpanoptycus.* (portabel) */
    MakeDirs(pathConf); MakeDirs(pathSave);
}
const char *PathConf(void) { return pathConf; }
const char *PathSave(void) { return pathSave; }

/* ================================================================== */
/* superpanoptycus.conf                                                    */
/* ================================================================== */

Cfg cfg;
int cfgHeroUnlock[HERO_UNLOCK_MAX] = { 2, 3, 5, 10, 13, 16, 20, 25, 30, 35, 40, 50, 60, 70, 80 };
int cfgHeroUnlockN = HERO_UNLOCK_MAX;
double cfgUpChance[UPGRADE_LEVELS] = { 100, 100, 100, 100, 80, 75, 70, 65, 60, 50, 40, 30, 25, 20, 10, 9, 8, 7, 5, 3 };
int gDebugFlag = 0;
CfgDef cfgDefs[] = {
#define X(n, d, mi, ma, r, g, desc) { #n, &cfg.n, d, mi, ma, r, g, desc, mi, ma, 1 },
    CFG_LIST(X)
#undef X
};
int cfgCount = (int)(sizeof cfgDefs / sizeof cfgDefs[0]);

/* Standard-Schrittweite der im Spiel änderbaren Einstellungen */
static double DefaultStep(const char *name) {
    if (!strcmp(name, "gamespeed")) return 0.1;
    if (!strcmp(name, "max_fps")) return 10;
    if (!strcmp(name, "render_height")) return 120;
    if (!strcmp(name, "render_distance")) return 128;
    if (!strcmp(name, "autosave_seconds")) return 5;
    return 1;
}

void CfgInit(void) {
    for (int i = 0; i < cfgCount; i++) {
        *cfgDefs[i].val = cfgDefs[i].def; cfgDefs[i].userMin = cfgDefs[i].min; cfgDefs[i].userMax = cfgDefs[i].max;
        cfgDefs[i].userStep = DefaultStep(cfgDefs[i].name);
    }
}

static CfgDef *FindCfg(const char *name, int *suffix) {   /* suffix: 0 = Wert, 1 = _min, 2 = _max, 3 = _step */
    size_t l = strlen(name);
    for (int i = 0; i < cfgCount; i++) {
        if (!strcmp(cfgDefs[i].name, name)) { *suffix = 0; return &cfgDefs[i]; }
        size_t n = strlen(cfgDefs[i].name);
        if (cfgDefs[i].ranged && (l == n + 4 || l == n + 5) && !strncmp(name, cfgDefs[i].name, n)) {
            if (!strcmp(name + n, "_min")) { *suffix = 1; return &cfgDefs[i]; }
            if (!strcmp(name + n, "_max")) { *suffix = 2; return &cfgDefs[i]; }
            if (!strcmp(name + n, "_step")) { *suffix = 3; return &cfgDefs[i]; }
        }
    }
    return NULL;
}

int CfgLoad(const char *path) {
    ConfDoc d;
    if (!ConfLoad(&d, path)) return 0;
    for (int i = 0; i < d.n; i++) {
        int suf;
        /* alte Schlüsselnamen (frühere Version von game.conf) */
        if (!strcmp(d.e[i].key, "renderHeight")) snprintf(d.e[i].key, sizeof d.e[i].key, "render_height");
        if (!strcmp(d.e[i].key, "renderDistance")) snprintf(d.e[i].key, sizeof d.e[i].key, "render_distance");
        if (!strcmp(d.e[i].key, "hero_slots_start") || !strcmp(d.e[i].key, "hero_slots_max")) continue;   /* abgelöst durch hero_unlock_levels */
        if (!strcmp(d.e[i].key, "upgrade_gold_factor") || !strcmp(d.e[i].key, "upgrade_gold_growth")) continue;   /* abgelöst durch Verstärkungssteine */
        if (!strcmp(d.e[i].key, "upgrade_chances")) {
            int n = 0; const char *p = d.e[i].val;
            while (*p && n < UPGRADE_LEVELS) {
                char *end; double v = strtod(p, &end);
                if (end == p) break;
                cfgUpChance[n++] = v < 0 ? 0 : v > 100 ? 100 : v;
                p = end; while (*p == ',' || *p == ' ' || *p == '\t') p++;
            }
            continue;
        }
        if (!strcmp(d.e[i].key, "hero_unlock_levels")) {
            int n = 0; const char *p = d.e[i].val;
            while (*p && n < HERO_UNLOCK_MAX) {
                char *end; long v = strtol(p, &end, 10);
                if (end == p) break;
                cfgHeroUnlock[n++] = (int)v;
                p = end; while (*p == ',' || *p == ' ' || *p == '\t') p++;
            }
            cfgHeroUnlockN = n;
            continue;
        }
        CfgDef *def = FindCfg(d.e[i].key, &suf);
        if (!def) { fprintf(stderr, "%s:%d: unbekannte Einstellung '%s' ignoriert\n", path, d.e[i].line, d.e[i].key); continue; }
        char *end; double v = strtod(d.e[i].val, &end);
        if (end == d.e[i].val) { fprintf(stderr, "%s:%d: '%s' ist keine Zahl\n", path, d.e[i].line, d.e[i].val); continue; }
        if (suf == 0) *def->val = v; else if (suf == 1) def->userMin = v; else if (suf == 2) def->userMax = v; else if (v > 0) def->userStep = v; else fprintf(stderr, "%s:%d: Schrittweite muss > 0 sein\n", path, d.e[i].line);
    }
    ConfFree(&d);
    return 1;
}

int CfgSave(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f, "# SuperPanoptycus - superpanoptycus.conf\n"
               "# Format:  name = wert     (Kommentare mit #)\n"
               "# Einstellungen, die im Spiel unter \"Einstellungen\" änderbar sind, haben einen\n"
               "# sinnvollen Bereich: name_min / name_max / name_step (Schrittweite). Werte außerhalb des Bereichs werden\n"
               "# aus dieser Datei unverändert übernommen und erst korrigiert, wenn sie im Spiel geändert werden.\n"
               "# Weitere Dateien im Ordner data/: strength.dat, tiers.dat, craft.dat, monsters.dat, shop.dat, maps.dat\n");
    fprintf(f, "\n# ---- Helden ----\n# Mindest-Spielerlevel für den zweiten, dritten, ... Helden (höchstens %d Werte; der erste Held ist von Anfang an da)\nhero_unlock_levels = ", HERO_UNLOCK_MAX);
    for (int i = 0; i < cfgHeroUnlockN; i++) fprintf(f, "%s%d", i ? "," : "", cfgHeroUnlock[i]);
    fprintf(f, "\n");
    fprintf(f, "\n# ---- Verstärken ----\n# Erfolgschance (%%) beim Verstärken eines Items mit bisherigem Item-Level 0, 1, ... 19 (genau %d Werte)\nupgrade_chances = ", UPGRADE_LEVELS);
    for (int i = 0; i < UPGRADE_LEVELS; i++) fprintf(f, "%s%.10g", i ? "," : "", cfgUpChance[i]);
    fprintf(f, "\n");
    const char *group = "";
    for (int i = 0; i < cfgCount; i++) {
        const CfgDef *d = &cfgDefs[i];
        if (strcmp(group, d->group)) { group = d->group; fprintf(f, "\n# ---- %s ----\n", group); }
        fprintf(f, "# %s\n%s = %.10g\n", d->desc, d->name, *d->val);
        if (d->ranged) fprintf(f, "%s_min = %.10g\n%s_max = %.10g\n%s_step = %.10g\n", d->name, d->userMin, d->name, d->userMax, d->name, d->userStep);
    }
    fclose(f);
    return 1;
}
