#ifndef GAME_H
#define GAME_H

/* Enthält die komplette Spiellogik inkl. Hauptschleife.
 * Kehrt zurück, sobald das Spiel beendet werden soll. */
void GameMain(void);

/* Lädt superpanoptycus.conf und data/{strength,tiers,monsters,maps}.dat. Rückgabe: Anzahl Fehler. */
int GameLoadConfigs(void);
/* Fenstergröße aus superpanoptycus.conf (gültig nach GameLoadConfigs) */
void GameWindowSize(int *w, int *h);

/* 1 = Savegame-Editor statt Spiel starten (Kommandozeile: --editor) */
void GameSetEditor(int on);
void GameSetEditorTouch(int on);   /* Editor: markieren + set/get statt Links-/Rechtsklick */

/* Werkzeuge (nur Desktop): --livemap (Fenster) und --dumpmaps (alle Karten als PNG, ohne Fenster; nach GameLoadConfigs) */
void GameLivemap(void);
int  GameDumpMaps(const char *dir);

#endif /* GAME_H */
