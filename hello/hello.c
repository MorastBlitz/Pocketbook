#include <inkview.h>

static int handler(int type, int par1, int par2) {
    if (type == EVT_SHOW) {
        ifont *f = OpenFont("LiberationSans", 40, 1);
        ClearScreen();
        SetFont(f, BLACK);
        DrawTextRect(0, ScreenHeight() / 3, ScreenWidth(), 60,
                     "Hallo vom eigenen Code!", ALIGN_CENTER);
        SetFont(f, DGRAY);
        char buf[128];
        snprintf(buf, sizeof buf, "Display %dx%d - Tippen zum Beenden", ScreenWidth(), ScreenHeight());
        DrawTextRect(0, ScreenHeight() / 2, ScreenWidth(), 60, buf, ALIGN_CENTER);
        FullUpdate();
        CloseFont(f);
    } else if (type == EVT_POINTERUP || type == EVT_KEYPRESS) {
        CloseApp();
    }
    return 0;
}

int main(void) { InkViewMain(handler); return 0; }
