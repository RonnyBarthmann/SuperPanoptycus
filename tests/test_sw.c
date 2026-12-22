/* Vergleichstest Software-Renderer / SDL-Renderer: zeichnet eine Testszene und speichert sie als BMP.
 *   test_sw <0|1 software> <bild.png> <ausgabe.bmp>   (SDL_VIDEODRIVER=dummy SUPERPANOPTYCUS_SOFTWARE=1 für den SDL-Pfad) */
#include <stdio.h>
#include <stdlib.h>
#include "../sdl_wrapper.h"

int main(int argc, char **argv)
{
    if (argc < 4) return 2;
    if (SDL_Wrapper_Init(640, 480, "t", atoi(argv[1]))) { printf("init failed\n"); return 2; }
    int img = LoadImage(argv[2]);
    if (!img) { printf("no image\n"); return 2; }
    int canvas = CreateImage(640, 480);
    DrawOutput(canvas);
    FillRect(0, 0, 640, 480, RGB(60, 90, 120));
    FillRect(10, 10, 200, 100, RGBA(255, 200, 0, 128));
    DrawImage(img, 20, 130, 100, 100);
    DrawImage(img, 140, 130, 37, 53);
    DrawImageTint(img, 200, 130, 100, 100, RGBA(255, 100, 50, 200));
    DrawImagePartTint(img, 4, 4, 20, 20, 320, 130, 100, 100, RGB(255, 255, 0));
    DrawImageRotated(img, 120, 330, 37.0, 1.5);
    DrawImageRotated(img, 260, 330, 90.0, 1.0);
    DrawImageRotated(img, 380, 330, 200.0, 0.7);
    DrawImageRotatedTint(img, 500, 330, 300.0, 2.0, RGBA(100, 255, 100, 180));
    DrawImageScreen(img, 560, 100, 120, 120, 25.0, RGBA(255, 160, 40, 255));
    DrawLine(10, 440, 630, 470, RGB(255, 255, 255));
    DrawLine(10, 470, 300, 420, RGBA(0, 0, 0, 128));
    SetClipRect(400, 400, 100, 60);
    FillRect(380, 380, 200, 200, RGBA(255, 0, 0, 160));
    ClearClipRect();
    Plot(5, 5, RGBA(1, 2, 3, 255));
    DrawOutput(0);
    DrawImage(canvas, 0, 0, 640, 480);
    FlipBuffers();
    SaveScreenshot(argv[3]);
    printf("point %08x\n", (unsigned)Point(5, 5));
    SDL_Wrapper_Quit();
    return 0;
}
