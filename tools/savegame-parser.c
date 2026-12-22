/* savegame-parser.c - "Disassembler" für den Spielstand.
 *
 * Liest die Spielstanddatei und schreibt ein Listing: Adresse (Dateioffset, hex), die Bytes und eine Deutung,
 * wie bei einem Debugger/Monitor. Die Feldadressen kommen per offsetof direkt aus den Strukturen des Spiels
 * (core.h), das Listing bleibt also bei Änderungen an Hero/Player/Item automatisch richtig.
 *
 *   superpanoptycus --showsave [--local] [--all]      im Spiel (ohne Fenster, danach Ende)
 *   savegame-parser [--local] [--all] [Datei]    eigenständiges Programm (make savegame-parser)
 *
 * --all zeigt auch unbenutzte Heldenplätze und leere Inventarplätze in voller Länge.
 * Bytes werden in Dateireihenfolge (little endian) gezeigt; Zahlen stehen daneben dezimal. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stddef.h>
#include <time.h>

#include "../core.h"
#include "savegame-parser.h"

#define SAVE_MAGIC     0x50414E37u

typedef struct { unsigned int magic; int stageCount, heroSize, playerSize; } SaveHeader;
typedef struct { long long saveTime; int chapters, perChapter, tail; } SaveHeaderExt;

static FILE *gOut;
static unsigned char *gCov;      /* welche Bytes schon beschrieben wurden */
static size_t gSize;
static const unsigned char *gData;
static size_t gCur;              /* Ende der zuletzt ausgegebenen Zeile: Lücken davor werden als Füllbytes gezeigt */
static int gInGap;

/* ---- Ausgabe ---- */
static void Emit(size_t off, size_t n, const char *fmt, ...) {
    char txt[512]; va_list ap; va_start(ap, fmt); vsnprintf(txt, sizeof txt, fmt, ap); va_end(ap);
    if (off + n > gSize) n = off < gSize ? gSize - off : 0;
    if (!gInGap && off > gCur && gCur > 0) { gInGap = 1; size_t a = gCur; gCur = off; size_t i = a;
        while (i < off) { if (gCov[i]) { i++; continue; } size_t j = i; while (j < off && !gCov[j]) j++; Emit(i, j - i, "(Füllbytes)"); i = j; }
        gInGap = 0; }
    gCur = off + n > gCur ? off + n : gCur;
    for (size_t i = 0; i < n; i++) gCov[off + i] = 1;
    size_t i = 0;
    do {
        size_t k = n - i > 8 ? 8 : n - i;
        fprintf(gOut, "%04zX:", off + i);
        for (size_t j = 0; j < 8; j++) { if (j < k) fprintf(gOut, " %02X", gData[off + i + j]); else fputs("   ", gOut); }
        if (i == 0) fprintf(gOut, " - %s", txt);
        fputc('\n', gOut);
        i += k;
    } while (i < n);
}

/* nur die erste Zeile (für lange, uninteressante Bereiche) */
static void EmitBrief(size_t off, size_t n, const char *fmt, ...) {
    gCur = off + n;
    char txt[512]; va_list ap; va_start(ap, fmt); vsnprintf(txt, sizeof txt, fmt, ap); va_end(ap);
    for (size_t i = 0; i < n && off + i < gSize; i++) gCov[off + i] = 1;
    fprintf(gOut, "%04zX:", off);
    for (size_t j = 0; j < 8; j++) { if (off + j < gSize && j < n) fprintf(gOut, " %02X", gData[off + j]); else fputs("   ", gOut); }
    fprintf(gOut, " - %s\n", txt);
    fprintf(gOut, "%04zX: ..  (bis %04zX, %zu Bytes)\n", off + 8, off + n - 1, n);
}

static void Section(size_t off, const char *fmt, ...) {
    char txt[256]; va_list ap; va_start(ap, fmt); vsnprintf(txt, sizeof txt, fmt, ap); va_end(ap);
    fprintf(gOut, "\n#%04zX - %s\n\n", off, txt);
}
static void Begin(size_t off) { gCur = off; }

/* Bytes in [a, b), die noch nicht beschrieben wurden (Alignment-Füllbytes) */
static void Gaps(size_t a, size_t b, const char *what) {
    size_t i = a;
    while (i < b && i < gSize) {
        if (gCov[i]) { i++; continue; }
        size_t j = i; while (j < b && j < gSize && !gCov[j]) j++;
        Emit(i, j - i, "%s", what);
        i = j;
    }
}

/* ---- Namen ---- */
static const char *CatNames[CAT_COUNT] = { "leer", "Waffe", "Nebenhand", "Helm", "Brustpanzer", "Handschuhe", "Stiefel", "Beutel",
                                           "Halskette", "Ring", "Trank", "Flügel", "Material", "Verstärkungsstein", "Schriftrolle" };
static const char *EqNames[EQ_COUNT] = { "Waffe", "Nebenhand", "Helm", "Brustpanzer", "Handschuhe", "Stiefel", "Tasche", "Halskette",
                                         "Ring 1", "Ring 2", "Trank 1", "Trank 2", "Trank 3", "Flügel" };
static const char *BuffNames[4] = { "Laufgeschwindigkeit", "Rüstung", "Angriff", "Angriffstempo" };

static const char *TierStr(int t) {
    static char b[4][48]; static int k;
    char *s = b[k++ & 3];
    if (t >= 0 && t < TIER_COUNT && Tiers[t].name[0]) snprintf(s, 48, "%s (%d)", Tiers[t].name, t);
    else snprintf(s, 48, "Stufe %d (ungültig?)", t);
    return s;
}
static const char *ClassStr(int c) {
    static char b[4][48]; static int k;
    char *s = b[k++ & 3];
    if (c >= 0 && c < CLASS_COUNT) snprintf(s, 48, "%s", ClassName(c)); else snprintf(s, 48, "Klasse %d (ungültig?)", c);
    return s;
}
static const char *Pick(const char *const *names, int n, int i) { return i >= 0 && i < n ? names[i] : "?"; }

/* ---- Feld-Helfer: Adresse, Wert, Beschreibung ---- */
static void FInt(size_t off, const char *name, int v, const char *dec) { Emit(off, 4, "%s = %d%s%s%s", name, v, dec ? "  (" : "", dec ? dec : "", dec ? ")" : ""); }
static void FUInt(size_t off, const char *name, unsigned v, const char *dec) { Emit(off, 4, "%s = %u (0x%X)%s%s", name, v, v, dec ? "  " : "", dec ? dec : ""); }
static void FDbl(size_t off, const char *name, double v) { Emit(off, 8, "%s = %.10g", name, v); }
static void FLL(size_t off, const char *name, long long v, const char *dec) { Emit(off, 8, "%s = %lld%s%s", name, v, dec ? "  " : "", dec ? dec : ""); }

/* ---- Item ---- */
static void EmitItem(size_t off, const Item *it, const char *label, int all) {
    static const Item zero;
    if (!memcmp(it, &zero, sizeof zero) && !all) { Emit(off, sizeof(Item), "%s: leer", label); return; }
    char nm[96] = "";
    const ItemDef *d = ItemDefOf(it);
    if (it->id[0]) ItemName(it, nm, sizeof nm);
    Emit(off, 0, "%s%s%s", label, nm[0] ? " = " : "", nm);
    { char idb[40]; memcpy(idb, it->id, 32); idb[32] = 0;
      Emit(off + offsetof(Item, id), sizeof it->id, "  Item-ID = \"%s\" (max. 31 Zeichen, 0-aufgefüllt)%s", idb, d->cat == CAT_NONE ? "  UNBEKANNT/inaktiv" : ""); }
    Emit(off, 0, "    => Kategorie %s, Stufe %s", Pick(CatNames, CAT_COUNT, d->cat), d->cat == CAT_SCROLL ? "-" : TierStr(d->tier));
    const char *what = "Wert";
    switch (d->cat) {
        case CAT_POTION: what = "Ladung (65535 = 100 %)"; break;
        case CAT_MATERIAL: case CAT_STONE: case CAT_SCROLL: what = "Stapelgröße"; break;
        case CAT_NONE: break;
        case CAT_BAG: case CAT_WINGS: what = "ungenutzt"; break;
        default: what = "Item-Level"; break;
    }
    Emit(off + offsetof(Item, value), 2, "  Wert = %u  (%s)", it->value, what);
    Gaps(off, off + sizeof(Item), "  (Füllbyte)");
}

/* ---- Player ---- */
static void ParsePlayer(size_t base, const Player *P, int all, int stageCount) {
    Section(base, "Spielerdaten (%zu Bytes)", sizeof(Player)); Begin(base);
    FDbl(base + offsetof(Player, gold), "Gold", P->gold);
    FLL(base + offsetof(Player, diamonds), "Diamanten", P->diamonds, NULL);
    for (int k = 0; k < SCR_COUNT; k++) {
        char nm[64], d[64] = "inaktiv"; snprintf(nm, sizeof nm, "%s bis (Unix)", ScrollName(k));
        if (P->scrollUntil[k] > 0) { time_t t = (time_t)P->scrollUntil[k]; strftime(d, sizeof d, "%d.%m.%Y %H:%M:%S", localtime(&t)); }
        FLL(base + offsetof(Player, scrollUntil) + (size_t)k * 8, nm, P->scrollUntil[k], d);
    }
    FInt(base + offsetof(Player, dayStamp), "Tagesnummer (lokal, Limit-Reset)", P->dayStamp, NULL);
    FInt(base + offsetof(Player, weekStamp), "Wochennummer (Montag = Wochenstart)", P->weekStamp, NULL);
    FInt(base + offsetof(Player, monthStamp), "Monatsnummer (Jahr*12+Monat)", P->monthStamp, NULL);
    for (int i = 0; i < MAX_SHOP_COUNTS; i++) {
        const ShopCount *c = &P->shopCounts[i];
        if (!c->id[0] && !all) { for (size_t q = 0; q < sizeof *c; q++) gCov[base + offsetof(Player, shopCounts) + (size_t)i * sizeof *c + q] = 1; continue; }
        char idb[40]; memcpy(idb, c->id, 32); idb[32] = 0;
        Emit(base + offsetof(Player, shopCounts) + (size_t)i * sizeof(ShopCount), sizeof(ShopCount), "Shop-Zähler[%d]: \"%s\" = %u Käufe, Limit-Art %u (1 täglich, 2 wöchentlich, 3 monatlich, 4 Savegame)", i, idb, c->n, c->per);
    }
    FInt(base + offsetof(Player, level), "Spieler-Level", P->level, NULL);
    FDbl(base + offsetof(Player, xp), "Spieler-EP", P->xp);
    int used = 0;
    static const Item zero;
    for (int i = 0; i < MAX_INV; i++) if (memcmp(&P->inv[i], &zero, sizeof zero)) used++;
    fprintf(gOut, "\n#%04zX - Inventar: %d von %d Plätzen belegt\n\n", base + offsetof(Player, inv), used, MAX_INV);
    for (int i = 0; i < MAX_INV; i++) {
        char l[32]; snprintf(l, sizeof l, "Inventar[%d]", i);
        EmitItem(base + offsetof(Player, inv) + (size_t)i * sizeof(Item), &P->inv[i], l, all);
    }
    fprintf(gOut, "\n#%04zX - Geschaffte Karten (je Byte: 1 = geschafft), %d Karten\n\n", base + offsetof(Player, cleared), stageCount);
    for (int s = 0; s < MAX_STAGES; s += 16) {
        char b[160]; int n = 0, any = 0;
        n += snprintf(b, sizeof b, "Karten %d-%d:", s, s + 15);
        for (int k = 0; k < 16; k++) { n += snprintf(b + n, sizeof b - n, " %d", P->cleared[s + k]); any |= P->cleared[s + k]; }
        if (any || all || s < stageCount) Emit(base + offsetof(Player, cleared) + s, 16, "%s", b);
        else { for (int k = 0; k < 16; k++) gCov[base + offsetof(Player, cleared) + s + k] = 1; }
    }
    fprintf(gOut, "\n#%04zX - Anordnungen (Held-Nr. je Feld, -1 = leer)\n\n", base + offsetof(Player, layouts));
    for (int l = 0; l < LAYOUT_COUNT; l++)
        Emit(base + offsetof(Player, layouts) + (size_t)l * 16, 16, "Anordnung %d: %d %d %d %d", l + 1, P->layouts[l][0], P->layouts[l][1], P->layouts[l][2], P->layouts[l][3]);
    FInt(base + offsetof(Player, activeLayout), "Aktive Anordnung", P->activeLayout, P->activeLayout >= 0 && P->activeLayout < LAYOUT_TABS ? "0 = Anordnung 1, 4 = 4x4-Anordnung" : "ungültig?");
    FLL(base + offsetof(Player, totalKills), "Besiegte Gegner gesamt", P->totalKills, NULL);
    Gaps(base, base + sizeof(Player), "(Füllbytes)");
}

/* ---- Held ---- */
static void ParseHero(size_t base, const Hero *H, int idx, int all) {
    if (!H->isHero && !all) {
        EmitBrief(base, sizeof(Hero), "Heldenplatz %d: unbenutzt (isHero = 0; mit --all in voller Länge)", idx);
        return;
    }
    Begin(base);
    Section(base, "Datenfeld vom Helden-Platz %d (%zu Bytes)%s", idx, sizeof(Hero), H->isHero ? "" : " - unbenutzt");
#define OFS(m) (base + offsetof(Hero, m))
    FInt(OFS(isHero), "Platz belegt", H->isHero, H->isHero ? "ja" : "nein");
    FInt(OFS(class), "Klasse", H->class, ClassStr(H->class));
    FInt(OFS(level), "Level", H->level, NULL);
    { char n[24]; memcpy(n, H->name, sizeof H->name); n[sizeof H->name - 1] = 0;
      Emit(OFS(name), sizeof H->name, "Name = \"%s\" (max. %d Zeichen, 0-terminiert)", n, (int)sizeof H->name - 1); }
    FDbl(OFS(xp), "Erfahrung (EP)", H->xp);
    for (int s = 0; s < EQ_COUNT; s++) { char l[48]; snprintf(l, sizeof l, "Ausrüstung %s", EqNames[s]); EmitItem(OFS(equip) + (size_t)s * sizeof(Item), &H->equip[s], l, all); }
    FInt(OFS(stage), "Karte (Stage)", H->stage, H->stage < 0 ? "-1 = im Lager" : NULL);
    FInt(OFS(inst), "Instanz (nur Laufzeit)", H->inst, NULL);
    FDbl(OFS(x), "Position x", H->x); FDbl(OFS(y), "Position y", H->y);
    FDbl(OFS(xTarget), "Laufziel x", H->xTarget); FDbl(OFS(yTarget), "Laufziel y", H->yTarget);
    FDbl(OFS(angle), "Blickrichtung (Grad, 0 = oben)", H->angle);
    FDbl(OFS(hp), "Leben", H->hp); FDbl(OFS(hpMax), "Leben max", H->hpMax);
    FDbl(OFS(mana), "Mana", H->mana); FDbl(OFS(manaMax), "Mana max", H->manaMax);
    FDbl(OFS(atk), "Angriff (abgeleitet)", H->atk); FDbl(OFS(def), "Rüstung (abgeleitet)", H->def);
    FDbl(OFS(crit), "Krit-Chance %", H->crit); FDbl(OFS(critMul), "Krit-Faktor", H->critMul);
    FDbl(OFS(atkSpeed), "Angriffstempo", H->atkSpeed); FDbl(OFS(moveSpeed), "Lauftempo", H->moveSpeed);
    FDbl(OFS(manaRegen), "Mana-Regeneration", H->manaRegen); FDbl(OFS(hpRegen), "Leben-Regeneration", H->hpRegen);
    FDbl(OFS(healPower), "Heilkraft", H->healPower); FDbl(OFS(block), "Block/Schadensminderung", H->block);
    FInt(OFS(capacity), "Kistenkapazität", H->capacity, NULL);
    FInt(OFS(autopilotEnabled), "Autopilot eingeschaltet", H->autopilotEnabled, H->autopilotEnabled ? "an" : "aus");
    FInt(OFS(autopilot), "Autopilot aktiv (Laufzeit)", H->autopilot, NULL);
    FInt(OFS(manualTimer), "Handsteuerung Restzeit (Frames)", H->manualTimer, NULL);
    FInt(OFS(waypoint), "Wegpunkt (Knoten im Wegbaum)", H->waypoint, NULL);
    FInt(OFS(retreat), "Rückzug", H->retreat, H->retreat ? "ja" : "nein");
    FInt(OFS(focus), "Fokus-Ziel (Monster-Nr., -1 = keins)", H->focus, NULL);
    FInt(OFS(walking), "läuft", H->walking, NULL); FDbl(OFS(walkCycle), "Laufanimation", H->walkCycle);
    FInt(OFS(attacking), "greift an", H->attacking, NULL); FDbl(OFS(attackCycle), "Angriffsanimation", H->attackCycle);
    FInt(OFS(attackTotal), "Angriffsdauer (Frames)", H->attackTotal, NULL);
    FInt(OFS(skilling), "wirkt Skill", H->skilling, NULL); FInt(OFS(skillActive), "aktiver Skill-Slot", H->skillActive, NULL);
    FInt(OFS(skillCycle), "Skill-Animation", H->skillCycle, NULL);
    for (int i = 0; i < 4; i++) { char l[40], d[64]; snprintf(l, sizeof l, "Skill-Slot %d", i + 1);
        int s = H->skillSlots[i]; if (s >= 0) snprintf(d, sizeof d, "Klasse %s, Skill %d", ClassName(s / SKILLS_PER_CLASS), s % SKILLS_PER_CLASS + 1); else snprintf(d, sizeof d, "leer");
        FInt(OFS(skillSlots) + (size_t)i * 4, l, s, d); }
    for (int i = 0; i < 4; i++) { char l[40]; snprintf(l, sizeof l, "Skill-Abklingzeit %d (Frames)", i + 1); FInt(OFS(skillCd) + (size_t)i * 4, l, H->skillCd[i], NULL); }
    for (int i = 0; i < 4; i++) { char l[56]; snprintf(l, sizeof l, "Buff %s: Restzeit (Frames)", BuffNames[i]); FInt(OFS(buffF) + (size_t)i * 4, l, H->buffF[i], NULL); }
    for (int i = 0; i < 4; i++) { char l[56]; snprintf(l, sizeof l, "Buff %s: Stärke %%", BuffNames[i]); FDbl(OFS(buffPct) + (size_t)i * 8, l, H->buffPct[i]); }
    for (int t = 0; t < TIER_COUNT; t++) { char l[64]; snprintf(l, sizeof l, "Kisten %s", TierStr(t)); FInt(OFS(chests) + (size_t)t * 4, l, H->chests[t], NULL); }
    for (int t = 0; t < TIER_COUNT; t++) { char l[64]; snprintf(l, sizeof l, "Kisten-Level %s", TierStr(t)); FInt(OFS(chestLevel) + (size_t)t * 4, l, H->chestLevel[t], NULL); }
    FDbl(OFS(stuckX), "Festhänge-Erkennung x", H->stuckX); FDbl(OFS(stuckY), "Festhänge-Erkennung y", H->stuckY);
    FInt(OFS(stuckT), "Festhänge-Zähler", H->stuckT, NULL); FInt(OFS(ignoreT), "Ziel ignorieren (Frames)", H->ignoreT, NULL);
    FInt(OFS(autoNext), "Auto-Weiter", H->autoNext, H->autoNext ? "an" : "aus");
    FInt(OFS(partner), "Partner (Helden-Nr., -1 = keiner)", H->partner, NULL);
    FLL(OFS(kills), "Besiegte Gegner", H->kills, NULL);
    FInt(OFS(mainOnly), "Nur Hauptweg", H->mainOnly, H->mainOnly ? "ja: keine Abzweige" : "nein: alle Abzweige");
    { char d[96] = ""; int n = 0; for (int t = 0; t < TIER_COUNT; t++) if (H->chestMask & (1u << t)) n += snprintf(d + n, sizeof d - n, "%s%s", n ? ", " : "sammelt: ", Tiers[t].name);
      FUInt(OFS(chestMask), "Kisten-Sammelmaske", H->chestMask, d); }
    Gaps(base, base + sizeof(Hero), "(Füllbytes)");
#undef OFS
}

/* ---- Datei ---- */
int SaveParse(const char *path, FILE *out, int all) {
    gOut = out;
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "Spielstand nicht lesbar: %s\n", path); return 1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *buf = (unsigned char *)malloc((size_t)sz + 16);
    if (!buf || fread(buf, 1, (size_t)sz, f) != (size_t)sz) { fprintf(stderr, "Lesefehler\n"); fclose(f); free(buf); return 1; }
    fclose(f);
    gData = buf; gSize = (size_t)sz;
    gCov = (unsigned char *)calloc(gSize + 16, 1);

    fprintf(out, "Spielstand: %s (%ld Bytes)\nGrößen im Programm: Item %zu, Hero %zu, Player %zu, Heldenplätze %d\n", path, sz, sizeof(Item), sizeof(Hero), sizeof(Player), MAX_HEROES);
    Section(0, "Kopf");
    if (gSize < sizeof(SaveHeader)) { fprintf(out, "Datei zu kurz für einen Kopf.\n"); free(buf); free(gCov); return 1; }
    SaveHeader h; memcpy(&h, buf, sizeof h);
    const char *mg = h.magic == SAVE_MAGIC ? "\"PAN7\" (Item-Strings, Diamanten, Schriftrollen, Shop-Zähler, neues Material)" : "UNBEKANNT (alte Spielstände werden nicht mehr gelesen)";
    FUInt(offsetof(SaveHeader, magic), "Kennung", h.magic, mg);
    FInt(offsetof(SaveHeader, stageCount), "Anzahl Karten", h.stageCount, NULL);
    FInt(offsetof(SaveHeader, heroSize), "Größe aller Helden (Bytes)", h.heroSize, h.heroSize == (int)(sizeof(Hero) * MAX_HEROES) ? "passt zu diesem Programm" : "PASST NICHT zu diesem Programm!");
    FInt(offsetof(SaveHeader, playerSize), "Größe Spielerdaten (Bytes)", h.playerSize, h.playerSize == (int)sizeof(Player) ? "passt zu diesem Programm" : "PASST NICHT zu diesem Programm!");
    size_t pos = sizeof h;
    if (h.magic == SAVE_MAGIC) {
        SaveHeaderExt e; if (gSize < pos + sizeof e) { fprintf(out, "Datei zu kurz.\n"); free(buf); free(gCov); return 1; }
        memcpy(&e, buf + pos, sizeof e);
        char d[64] = "unbekannt"; if (e.saveTime > 0) { time_t t = (time_t)e.saveTime; strftime(d, sizeof d, "%d.%m.%Y %H:%M:%S", localtime(&t)); }
        FLL(pos + offsetof(SaveHeaderExt, saveTime), "Speicherzeit (Unix)", e.saveTime, d);
        FInt(pos + offsetof(SaveHeaderExt, chapters), "Kapitel", e.chapters, NULL);
        FInt(pos + offsetof(SaveHeaderExt, perChapter), "Karten je Kapitel", e.perChapter, NULL);
        FInt(pos + offsetof(SaveHeaderExt, tail), "Tempel+Ruinen-Karten", e.tail, NULL);
        Gaps(pos, pos + sizeof e, "(Füllbytes)");
        pos += sizeof e;
    }
    if (h.magic != SAVE_MAGIC) { fprintf(out, "\nKeine SuperPanoptycus-Spielstanddatei.\n"); free(buf); free(gCov); return 1; }
    size_t need = pos + sizeof(Player) + sizeof(Hero) * MAX_HEROES;
    if (gSize < need) { fprintf(out, "\nDatei zu kurz: erwartet %zu Bytes, vorhanden %zu (anderes Format/Version?)\n", need, gSize); }
    Player *P = (Player *)calloc(1, sizeof(Player));
    Hero *Hs = (Hero *)calloc(MAX_HEROES, sizeof(Hero));
    memcpy(P, buf + pos, gSize - pos < sizeof(Player) ? gSize - pos : sizeof(Player));
    ParsePlayer(pos, P, all, h.stageCount);
    size_t hb = pos + sizeof(Player);
    if (gSize > hb) memcpy(Hs, buf + hb, gSize - hb < sizeof(Hero) * MAX_HEROES ? gSize - hb : sizeof(Hero) * MAX_HEROES);
    int nh = 0; for (int i = 0; i < MAX_HEROES; i++) nh += Hs[i].isHero != 0;
    fprintf(out, "\n#%04zX - Helden: %d von %d Plätzen belegt\n", hb, nh, MAX_HEROES);
    for (int i = 0; i < MAX_HEROES; i++) if (hb + (size_t)(i + 1) * sizeof(Hero) <= gSize) ParseHero(hb + (size_t)i * sizeof(Hero), &Hs[i], i, all);
    if (gSize > need) { fputc('\n', out); Emit(need, gSize - need, "unbekannte Zusatzdaten (%zu Bytes)", gSize - need); }
    fprintf(out, "\nEnde: %zu Bytes.\n", gSize);
    free(P); free(Hs); free(buf); free(gCov);
    return 0;
}

#ifdef SAVEPARSER_MAIN
int main(int argc, char **argv) {
    int local = 0, all = 0; const char *file = NULL, *data = "data";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--local") || !strcmp(argv[i], "--portable")) local = 1;
        else if (!strcmp(argv[i], "--all")) all = 1;
        else if (!strcmp(argv[i], "--data") && i + 1 < argc) data = argv[++i];
        else if (argv[i][0] != '-') file = argv[i];
        else { fprintf(stderr, "Aufruf: savegame-parser [--local] [--all] [--data DATENORDNER] [Spielstand]\n"); return 2; }
    }
    PathsInit(local);
    LoadItemConfigs(data);                 /* nur für Namen; Fehler sind hier nicht schlimm */
    return SaveParse(file ? file : PathSave(), stdout, all);
}
#endif
