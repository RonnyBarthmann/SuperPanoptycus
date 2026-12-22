#ifndef CONFIG_H
#define CONFIG_H

/* ------------------------------------------------------------------
 * Konfigurationsdateien
 *
 *  superpanoptycus.conf Einstellungen und Balancing-Faktoren (name = wert).
 *                 Einstellungen mit sinnvollem Bereich haben zusätzlich
 *                 name_min / name_max.
 *  data/strength.datStärke-Tabellen für Waffen/Rüstung, Klassenwerte
 *  data/tiers.dat    Werte pro Stufe (Normal ... Legendär)
 *  data/monsters.dat Monstertypen
 *  data/maps.dat     Kapitel, Karten, Tempel, Ruinen
 *
 * Alle Dateien: "# Kommentar", "name = wert", "[abschnitt]".
 * ------------------------------------------------------------------ */

/* ---- generischer Parser ---- */

typedef struct {
    int   sec;          /* laufende Nummer des Abschnitts (0 = vor dem ersten) */
    int   line;
    char  key[48];
    char *val;
} ConfEntry;

typedef struct {
    char       path[128];
    ConfEntry *e;
    int        n, cap;
    int        nsec;                 /* Anzahl Abschnitte (ohne Abschnitt 0)  */
    char       secName[256][24];     /* Name je Abschnitt (Index = sec)       */
} ConfDoc;

extern int confErrors;               /* Anzahl gemeldeter Fehler               */

int         ConfLoad(ConfDoc *d, const char *path);       /* 0 = Datei fehlt  */
void        ConfFree(ConfDoc *d);
int         ConfSectionCount(const ConfDoc *d, const char *name);
int         ConfSection(const ConfDoc *d, const char *name, int k);   /* sec-ID des k-ten Abschnitts */
void        ConfError(const ConfDoc *d, int line, const char *fmt, ...);
const char *ConfStr(ConfDoc *d, int sec, const char *key, int required);
double      ConfNum(ConfDoc *d, int sec, const char *key);            /* Pflichtwert */
double      ConfNumOpt(ConfDoc *d, int sec, const char *key, double def);
int         ConfNums(ConfDoc *d, int sec, const char *key, double *out, int max, int required);
int         ConfNext(const ConfDoc *d, int sec, const char *key, int *iter, const char **val, int *line);
int         ConfParseNums(const char *s, double *out, int max);

/* ---- game.conf ---- */

/* X(name, default, min, max, ranged, gruppe, beschreibung)
 * ranged = 1: Einstellung für Spieler mit sinnvollem Bereich (name_min / name_max). */
#define CFG_LIST(X) \
 X(window_width,        1280, 320, 7680, 0, "Fenster und Anzeige", "Startbreite des Fensters in Pixeln") \
 X(window_height,        720, 200, 4320, 0, "Fenster und Anzeige", "Starthöhe des Fensters in Pixeln") \
 X(fullscreen,             0,   0,    1, 1, "Fenster und Anzeige", "Vollbild (0 = Fenster, 1 = Vollbild)") \
 X(render_height,       1080, 360, 2160, 1, "Fenster und Anzeige", "Interne Render-Auflösung (Höhe in Pixeln, Breite = 16:9)") \
 X(render_distance,     1024, 256, 4096, 1, "Fenster und Anzeige", "Sichtweite der Kartenkacheln") \
 X(vsync,                  1,   0,    1, 1, "Fenster und Anzeige", "Vertikale Synchronisation (0 = aus, 1 = an)") \
 X(force_software,         0,   0,    1, 0, "Fenster und Anzeige", "Software-Renderer erzwingen (0 = nur wenn die Grafikkarte nicht nutzbar ist, 1 = immer; auch: --software oder SUPERPANOPTYCUS_SOFTWARE_RENDERING=1)") \
 X(sw_threads,             -1,  -1,   64, 0, "Fenster und Anzeige", "Render-Threads des Software-Renderers (0 = aus, -1 = halbe Anzahl der System-Threads, ab 2; n = feste Anzahl)") \
 X(max_fps,               60,   0,  360, 1, "Fenster und Anzeige", "Maximale Bildrate (0 = unbegrenzt)") \
 X(floating_text,          1,   0,    1, 1, "Fenster und Anzeige", "Schadenszahlen anzeigen (0 = aus, 1 = an)") \
 X(map_chunk_size,       512, 128, 4096, 0, "Kartenerzeugung", "Kantenlänge der erzeugten Kartenstücke (Zweierpotenz: 128 bis 4096)") \
 X(map_workers,            0,  -1,   32, 0, "Kartenerzeugung", "Threads für die Kartenerzeugung (0 = automatisch: Kerne - 1, -1 = keine Threads)") \
 X(map_memory_mb,          0,   0, 1e5, 0, "Kartenerzeugung", "Speichergrenze für Kartenstücke in MB (0 = automatisch: ein Viertel des freien Arbeitsspeichers, 128 bis 2048)") \
 X(map_timeout_seconds,  120,   0, 1e6, 0, "Kartenerzeugung", "Ungenutzte Kartenstücke werden nach dieser Zeit verworfen (0 = nie)") \
 X(gamespeed,              1, 0.1,    4, 1, "Spielablauf", "Spielgeschwindigkeit (1 = normal, kleiner als 1 = Zeitlupe)") \
 X(autosave_seconds,      30,   5,  600, 1, "Spielablauf", "Automatisches Speichern alle x Sekunden") \
 X(start_gold,           150,   0, 1e12, 0, "Spielablauf", "Gold bei einem neuen Spiel") \
 X(collision,              1,   0,    1, 1, "Spielablauf", "Kollision mit Wänden (0 = aus: Helden, Monster und Geschosse laufen durch alles, 1 = an)") \
 X(start_material,        20,   0, 9999, 0, "Spielablauf", "Eisen bei einem neuen Spiel") \
 X(debug,                  0,   0,    1, 0, "Entwickleroptionen", "1 = Entwicklermodus: zeigt Sichtweite, Spielgeschwindigkeit und Autospeichern in den Einstellungen (auch per --debug)") \
 X(power_base,             5,   0, 1e12, 0, "Progression", "Grundwert der Stärke-Kurve bei Level 0 (PowerCurve = base * 10^(exp * Level / 100))") \
 X(power_exp,        5.69897,   0,   20, 0, "Progression", "Steilheit der Stärke-Kurve (5.7 = 5 bei Level 0, 2.5 Mio bei Level 100)") \
 X(monster_hp_factor,      6,   0, 1e12, 0, "Progression", "Monster-Leben = Faktor * Stärke-Kurve(Map-Level)") \
 X(monster_atk_factor,   0.5,   0, 1e12, 0, "Progression", "Monster-Angriff = Faktor * Stärke-Kurve(Map-Level)") \
 X(monster_armor_factor,   4,   0, 1e12, 0, "Progression", "Monster-Rüstung = Faktor * Stärke-Kurve(Map-Level)") \
 X(monster_count_per_level, 0.01, 0, 10, 0, "Progression", "Zusätzliche Monster je Spawnpunkt und Map-Level (0.01 = bei Level 100 doppelt so viele)") \
 X(gold_per_kill_factor, 0.6,   0, 1e12, 0, "Progression", "Gold pro Kill = Faktor * Stärke-Kurve(Monster-Level) * Gold-Faktor der Monsterstufe") \
 X(stage_bonus_first,     60,   0, 1e9, 0, "Progression", "Gold-Bonus beim ersten Abschluss einer Karte (Vielfaches des Kill-Golds)") \
 X(stage_bonus_repeat,    15,   0, 1e9, 0, "Progression", "Gold-Bonus bei jedem weiteren Abschluss einer Karte") \
 X(hero_xp_base,         100,   0, 1e12, 0, "Progression", "Erfahrung für Held-Level 1: base * 10^(growth * Level + curve * (Level/100)^2)") \
 X(hero_xp_growth,      0.05,   0,    1, 0, "Progression", "Lineares Wachstum der Heldenerfahrung (Exponent je Level)") \
 X(hero_xp_curve,        3.3,   0,   20, 0, "Progression", "Zusätzliche Verteuerung hoher Held-Level (quadratischer Exponent)") \
 X(kill_xp_base,           4,   0, 1e12, 0, "Progression", "Erfahrung je Kill = base * 10^(growth * Monster-Level)") \
 X(kill_xp_growth,      0.05,   0,    1, 0, "Progression", "Wachstum der Kill-Erfahrung je Monster-Level") \
 X(player_xp_base,       300,   0, 1e12, 0, "Progression", "Erfahrung für Spieler-Level 1: base * 10^(growth * Level)") \
 X(player_xp_growth,    0.05,   0,    1, 0, "Progression", "Wachstum der Spieler-Erfahrung je Level") \
 X(player_xp_share,        1,   0,  100, 0, "Progression", "Anteil der Kill-Erfahrung, den der Spieler zusätzlich erhält (1 = gleich viel wie der Held)") \
 X(hero_hp_base,         150,   0, 1e12, 0, "Helden", "Leben eines Helden bei Level 0 (mal Klassenfaktor)") \
 X(hero_hp_growth,       4.6,   0,   20, 0, "Helden", "Lebenswachstum: 10^(growth * Level / 100)") \
 X(hero_mana_base,       100,   0, 1e12, 0, "Helden", "Mana bei Level 0 (mal Klassenfaktor)") \
 X(hero_mana_growth,     1.2,   0,   20, 0, "Helden", "Manawachstum: 10^(growth * Level / 100)") \
 X(hero_atk_base,          3,   0, 1e12, 0, "Helden", "Angriff bei Level 0 (mal Klassenfaktor)") \
 X(hero_atk_growth,        3,   0,   20, 0, "Helden", "Angriffswachstum: 10^(growth * Level / 100)") \
 X(mapgen_lookahead,       1.0,   0,   10, 0, "Karten", "Vorausschau in Sekunden: Karten werden dort zuerst erzeugt, wo der Held voraussichtlich sein wird (0 = aus)") \
 X(hero_aggro_range,     720,   0, 1e5, 0, "Helden", "Entfernung, ab der der Autopilot Gegner angreift") \
 X(hero_retreat_hp,     0.22,   0,    1, 0, "Helden", "Autopilot zieht sich zurück, wenn das Leben darunter fällt (Anteil) und kein Heiltrank da ist") \
 X(hero_retreat_resume_hp, 0.6, 0,    1, 0, "Helden", "Autopilot kämpft wieder, wenn das Leben darüber liegt (Anteil)") \
 X(death_cooldown_seconds, 300, 0, 1e6, 0, "Helden", "Sekunden Wartezeit nach dem Tod eines Helden (bzw. der Gruppe), bis die Karte neu startet") \
 X(party_hp_mul,         1.6,   0, 1e6, 0, "Karten", "Monster-Leben-Faktor auf Karten für zwei Helden") \
 X(temple_hp_mul,          6,   0, 1e6, 0, "Karten", "Tempel: Monster-Leben-Faktor (zähe Gegner)") \
 X(temple_atk_mul,       0.5,   0, 1e6, 0, "Karten", "Tempel: Monster-Angriff-Faktor") \
 X(temple_xp_mul,        1.6,   0, 1e6, 0, "Karten", "Tempel: Erfahrungs-Faktor") \
 X(ruins_hp_mul,         0.6,   0, 1e6, 0, "Karten", "Ruinen: Monster-Leben-Faktor") \
 X(ruins_atk_mul,          5,   0, 1e6, 0, "Karten", "Ruinen: Monster-Angriff-Faktor (harte Gegner)") \
 X(ruins_xp_mul,         1.6,   0, 1e6, 0, "Karten", "Ruinen: Erfahrungs-Faktor") \
 X(miniboss_tier,          2,   0,    5, 0, "Monster", "Stufe der Zwischenbosse (0 = Normal ... 5 = Legendär)") \
 X(boss_tier,              4,   0,    5, 0, "Monster", "Stufe der Endbosse") \
 X(miniboss_size,        1.3,   0,   10, 0, "Monster", "Größenfaktor Zwischenboss") \
 X(boss_size,            1.7,   0,   10, 0, "Monster", "Größenfaktor Endboss") \
 X(boss_speed_mul,       0.9,   0,   10, 0, "Monster", "Tempofaktor Endboss") \
 X(monster_aggro,        900,   0, 1e5, 0, "Monster", "Aggro-Reichweite normaler Monster") \
 X(boss_aggro,          1200,   0, 1e5, 0, "Monster", "Aggro-Reichweite von Bossen und Zwischenbossen") \
 X(monster_active_range, 1400,  300, 1e5, 0, "Monster", "Nur Monster in dieser Entfernung zu einem Helden bewegen sich und kämpfen") \
 X(monster_density,        1.0,   0,  100, 0, "Monster", "Faktor für die Anzahl der Monster auf den Karten (1 = Standard)") \
 X(chest_base_capacity,   10,   0, 1e6, 0, "Kisten und Items", "Kistenkapazität eines Helden ohne Ausrüstung") \
 X(chest_item_percent,    15,   0,  100, 0, "Kisten und Items", "Wahrscheinlichkeit (%), dass eine Kiste ein Item statt Material enthält") \
 X(chest_wings_den,      400,   1, 1e9, 0, "Kisten und Items", "Flügel: 1 von x Kisten (extrem selten)") \
 X(level_skip_chance,     20,   0,  100, 0, "Kisten und Items", "Chance (%), dass eine gelungene Verstärkung von Level 19 direkt auf 21 springt") \
 X(scroll_hours,           3,   0,  720, 0, "Kisten und Items", "Wirkdauer einer Schriftrolle in Stunden (Echtzeit; mehrere addieren sich)") \
 X(loot_w_weapon,         20,   0, 1e6, 0, "Kisten und Items", "Gewicht Waffen bei Item-Drops") \
 X(loot_w_offhand,         8,   0, 1e6, 0, "Kisten und Items", "Gewicht Sekundärwaffen") \
 X(loot_w_helm,            8,   0, 1e6, 0, "Kisten und Items", "Gewicht Helme") \
 X(loot_w_chest,           8,   0, 1e6, 0, "Kisten und Items", "Gewicht Brustpanzer") \
 X(loot_w_gloves,          8,   0, 1e6, 0, "Kisten und Items", "Gewicht Handschuhe") \
 X(loot_w_boots,           8,   0, 1e6, 0, "Kisten und Items", "Gewicht Stiefel") \
 X(loot_w_bag,             6,   0, 1e6, 0, "Kisten und Items", "Gewicht Tragetaschen") \
 X(loot_w_potion,         14,   0, 1e6, 0, "Kisten und Items", "Gewicht Tränke") \
 X(loot_w_ring,           10,   0, 1e6, 0, "Kisten und Items", "Gewicht Ringe") \
 X(loot_w_necklace,        5,   0, 1e6, 0, "Kisten und Items", "Gewicht Halsketten (halb so oft wie Ringe)") \
 X(autopilot_watchdog_minutes, 10, 0, 1e4, 0, "Autopilot", "Hat ein Held so lange keinen neuen Wegpunkt erreicht (Spielminuten), wird er zum Start versetzt und alle Wegpunkte gelten wieder als unentdeckt (0 = aus)") \
 X(view_click_cooldown_ms, 500, 0, 5000, 0, "Autopilot", "Nach dem Öffnen einer Helden-Ansicht werden Klicks auf die Karte so lange ignoriert (Millisekunden), damit der Autopilot nicht unterbrochen wird") \
 X(offline_max_hours,      36,   0, 1e4, 0, "Spielstand", "Abwesenheit, die höchstens in Offline-Punkte umgerechnet wird (Stunden; 0 = keine Punkte)") \
 X(offline_points_per_hour, 60,  0, 1e5, 0, "Spielstand", "Offline-Punkte je Stunde Abwesenheit (zugleich der Preis für 1 Stunde Offline-Zeit nachholen)") \
 X(offline_points_max,    3000,  0, 1e7, 0, "Spielstand", "Absolutes Maximum an Offline-Punkten (ältere Spielstände starten damit)") \
 X(offline_scroll_cost,     30,  0, 1e5, 0, "Spielstand", "Preis in Offline-Punkten für 1 Stunde Wirkung einer Schriftrolle") \
 X(offline_mode,            1,   0, 1,   0, "Spielstand", "Nachholen von Offline-Zeit: 1 = Näherung (sofort berechnet, Ertrag etwas unter dem Online-Wert), 0 = Schritt für Schritt nachspielen (genau, aber langsam)")

typedef struct {
#define X(n, d, mi, ma, r, g, desc) double n;
    CFG_LIST(X)
#undef X
} Cfg;

typedef struct {
    const char *name; double *val; double def, min, max; int ranged; const char *group, *desc;
    double userMin, userMax;      /* name_min / name_max (nur ranged) */
    double userStep;              /* name_step: Schrittweite für +/- und Mausrad (nur ranged) */
} CfgDef;

extern Cfg    cfg;
extern CfgDef cfgDefs[];
extern int    cfgCount;

void CfgInit(void);                                  /* Standardwerte */
int  CfgLoad(const char *path);                      /* 0 = Datei fehlt (Standardwerte bleiben) */
/* Pfade: Konfiguration und Spielstand liegen im Benutzerverzeichnis
 * (Linux ~/.config/superpanoptycus/superpanoptycus.conf, ~/.local/share/superpanoptycus/superpanoptycus.dat,
 * Windows %APPDATA%\\superpanoptycus), mit local=1 stattdessen in data/ (portabel). */
#define DATA_DIR "data"
void PathsInit(int local);
const char *PathConf(void);
const char *PathSave(void);
/* Mindest-Spielerlevel für den 2., 3., ... Helden (hero_unlock_levels = a,b,c,...) */
#define HERO_UNLOCK_MAX 15
extern int cfgHeroUnlock[HERO_UNLOCK_MAX];
extern int cfgHeroUnlockN;
/* Erfolgschance (%) beim Verstärken je bisherigem Item-Level 0..19 (upgrade_chances = a,b,c,...) */
#define UPGRADE_LEVELS 20
extern double cfgUpChance[UPGRADE_LEVELS];
extern int gDebugFlag;                 /* --debug auf der Kommandozeile */
#define DebugMode() (gDebugFlag || cfg.debug != 0)
/* Wandkollision: nur im Debug-Modus abschaltbar; ohne --debug immer an */
#define CollisionOn() (!DebugMode() || cfg.collision)
int  CfgSave(const char *path);                      /* schreibt game.conf mit Kommentaren */

#endif /* CONFIG_H */
