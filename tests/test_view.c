/* Test der Zwei-Finger-Zoom-Geste (Wrapper + view.h), ohne Display:
 *   SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1 ./tests/bin/test_view */
#include <SDL.h>
#include <stdio.h>
#include <math.h>
#include "../sdl_wrapper.h"
#include "../view.h"

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static void Finger(Uint32 type, int id, double x, double y) {
    SDL_Event e; SDL_zero(e);
    e.type = type; e.tfinger.touchId = 1; e.tfinger.fingerId = id; e.tfinger.x = (float)x; e.tfinger.y = (float)y;
    SDL_PushEvent(&e);
}

int main(void) {
    if (SDL_Wrapper_Init(1600, 720, "t", 0)) { printf("init failed\n"); return 2; }
    int ww = WindowWidth(), wh = WindowHeight();
    /* Canvas 16:9 in 20:9-Fenster: eingepasst (Balken links/rechts) */
    double rw = wh * 16.0 / 9.0, rh = wh;
    View v; ViewReset(&v);
    CHECK(ww == 1600 && wh == 720, "Fenstergröße %dx%d", ww, wh);

    /* --- Einzelner Finger = Klick, ohne Geste --- */
    Finger(SDL_FINGERDOWN, 1, 0.5, 0.5); Finger(SDL_FINGERUP, 1, 0.5, 0.5); FlipBuffers();
    CHECK(GetMousePressed(1) && GetMouseReleased(1), "Antippen muss Klick erzeugen");
    CHECK(GetMouseX() == 800 && GetMouseY() == 360, "Zeigerposition nach Tipp: %d,%d", GetMouseX(), GetMouseY());
    FlipBuffers();
    CHECK(!GetMousePressed(1) && GetMouseX() == -1, "nach dem Tipp kein Zeiger mehr");

    /* --- Geste: auseinanderziehen = hineinzoomen --- */
    Finger(SDL_FINGERDOWN, 1, 0.45, 0.5); FlipBuffers(); SDL_Delay(5);
    Finger(SDL_FINGERDOWN, 2, 0.55, 0.5); FlipBuffers();
    CHECK(!GetMousePressed(1) && !GetMouseIsPressed(1), "zweiter Finger darf keinen Klick auslösen");
    CHECK(GetMouseX() == -1, "während der Geste kein Zeiger");
    double ratio, a, b, c, d;
    CHECK(!GetPinchGesture(&ratio, &a, &b, &c, &d), "noch keine Bewegung");
    Finger(SDL_FINGERMOTION, 1, 0.40, 0.5); Finger(SDL_FINGERMOTION, 2, 0.60, 0.5); FlipBuffers();
    CHECK(GetPinchGesture(&ratio, &a, &b, &c, &d), "Geste erkannt");
    CHECK(fabs(ratio - 2.0) < 1e-6, "ratio %.4f", ratio);
    ViewApplyGesture(&v, ww, wh, rw, rh, ratio, a, b, c, d);
    CHECK(fabs(v.zoom - 2.0) < 1e-6, "zoom %.4f", v.zoom);
    ViewRect r = ViewGetRect(&v, ww, wh, rw, rh);
    CHECK(r.y <= 0 && r.y + r.h >= wh, "vertikal füllt das Fenster: y=%.1f h=%.1f", r.y, r.h);
    CHECK(r.x <= 0 && r.x + r.w >= ww, "horizontal füllt das Fenster: x=%.1f w=%.1f", r.x, r.w);

    /* --- weiter hineinzoomen bis zum Maximum --- */
    for (int i = 0; i < 10; i++) ViewApplyGesture(&v, ww, wh, rw, rh, 1.7, 800, 360, 800, 360);
    CHECK(fabs(v.zoom - VIEW_MAX_ZOOM) < 1e-9, "max zoom %.3f", v.zoom);

    /* --- verschieben bis an alle Ränder: Rand darf nie ins Bild --- */
    int dirs[4][2] = { {5000, 0}, {-5000, 0}, {0, 5000}, {0, -5000} };
    for (int k = 0; k < 4; k++) {
        ViewApplyGesture(&v, ww, wh, rw, rh, 1.0, 800, 360, 800 + dirs[k][0], 360 + dirs[k][1]);
        r = ViewGetRect(&v, ww, wh, rw, rh);
        CHECK(r.x <= 1e-6 && r.x + r.w >= ww - 1e-6 && r.y <= 1e-6 && r.y + r.h >= wh - 1e-6,
              "Rand im Bild nach Verschieben %d: x=%.1f y=%.1f w=%.1f h=%.1f", k, r.x, r.y, r.w, r.h);
    }

    /* --- zusammenschieben: kommt exakt zum Vollbild (zoom 1, mittig) zurück --- */
    for (int i = 0; i < 40; i++) ViewApplyGesture(&v, ww, wh, rw, rh, 0.8, 100, 100, 100, 100);
    CHECK(v.zoom == 1.0 && v.u0 == 0.5 && v.v0 == 0.5, "zurück im Vollbild: z=%.3f u0=%.3f v0=%.3f", v.zoom, v.u0, v.v0);
    r = ViewGetRect(&v, ww, wh, rw, rh);
    CHECK(fabs(r.x - (ww - rw) / 2) < 1e-6 && r.y == 0 && fabs(r.w - rw) < 1e-6 && r.h == wh, "Vollbild-Rechteck wie vorher");

    /* --- Fokus: der Punkt unter den Fingern bleibt unter den Fingern --- */
    ViewReset(&v);
    double px = 1000, py = 200;                     /* Fensterpunkt */
    r = ViewGetRect(&v, ww, wh, rw, rh);
    double u = (px - r.x) / r.w, w2 = (py - r.y) / r.h;
    ViewApplyGesture(&v, ww, wh, rw, rh, 2.0, px, py, px, py);
    r = ViewGetRect(&v, ww, wh, rw, rh);
    CHECK(fabs((px - r.x) / r.w - u) < 1e-6 && fabs((py - r.y) / r.h - w2) < 1e-6, "Fokuspunkt bleibt stehen");

    /* --- Drehen des Geräts (anderes Seitenverhältnis) behält gültigen Zustand --- */
    int ww2 = 720, wh2 = 1600; double rw2 = ww2, rh2 = ww2 * 9.0 / 16.0;
    ViewClamp(&v, ww2, wh2, rw2, rh2);
    r = ViewGetRect(&v, ww2, wh2, rw2, rh2);
    CHECK(r.w >= ww2 - 1e-6 || fabs(r.x - (ww2 - r.w) / 2) < 1e-6, "Hochformat bleibt gültig");

    /* --- Fingerende: restlicher Finger löst keinen Klick aus --- */
    Finger(SDL_FINGERUP, 2, 0.6, 0.5); FlipBuffers();
    CHECK(!GetMousePressed(1), "Loslassen eines Fingers der Geste ist kein Klick");
    Finger(SDL_FINGERUP, 1, 0.4, 0.5); FlipBuffers(); FlipBuffers();
    CHECK(!GetMousePressed(1) && !GetMouseReleased(1), "kein Klick nach Gestenende");
    /* danach funktioniert Tippen wieder */
    Finger(SDL_FINGERDOWN, 3, 0.2, 0.2); Finger(SDL_FINGERUP, 3, 0.2, 0.2); FlipBuffers();
    CHECK(GetMousePressed(1), "Tippen nach Geste funktioniert wieder");

    /* --- Halten = gedrückt (Laufen) --- */
    FlipBuffers();
    Finger(SDL_FINGERDOWN, 4, 0.3, 0.3); FlipBuffers(); SDL_Delay(120); FlipBuffers();
    CHECK(GetMouseIsPressed(1), "gehaltener Finger = gehaltene Taste");
    Finger(SDL_FINGERUP, 4, 0.3, 0.3); FlipBuffers();
    CHECK(GetMouseReleased(1) && !GetMouseIsPressed(1), "Loslassen");

    SDL_Wrapper_Quit();
    printf(fails ? "%d FEHLER\n" : "alle Tests bestanden\n", fails);
    return fails != 0;
}
