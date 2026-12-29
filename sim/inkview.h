/* Minimal inkview stand-in for rendering the apps on the Mac (screenshots, tests). */
#ifndef SIM_INKVIEW_H
#define SIM_INKVIEW_H
#include <stddef.h>
typedef struct ifont_s { char *name; int size; int bold; } ifont;
typedef void (*iv_menuhandler)(int);
typedef void (*iv_dialoghandler)(int);
typedef void (*iv_timerproc)(void);
typedef int (*iv_handler)(int, int, int);
typedef struct imenu_s { short type, index; char *text; struct imenu_s *submenu; } imenu;
enum { ITEM_HEADER = 1, ITEM_ACTIVE, ITEM_INACTIVE, ITEM_SEPARATOR };
enum { ICON_INFORMATION = 1, ICON_QUESTION, ICON_WARNING };
enum { EVT_INIT = 21, EVT_EXIT, EVT_SHOW, EVT_HIDE, EVT_KEYPRESS, EVT_POINTERUP, EVT_POINTERDOWN,
       EVT_POINTERLONG, EVT_FOREGROUND, EVT_BACKGROUND, EVT_POINTERMOVE, EVT_POINTERDRAG };
enum { IV_KEY_BACK = 1, IV_KEY_HOME, IV_KEY_MENU, IV_KEY_PREV, IV_KEY_NEXT,
       IV_KEY_LEFT, IV_KEY_RIGHT };
enum { ALIGN_LEFT = 1, ALIGN_CENTER = 2, ALIGN_RIGHT = 4, VALIGN_TOP = 16, VALIGN_MIDDLE = 32,
       VALIGN_BOTTOM = 64, DOTS = 512 };
#define PANEL_DISABLED 0
#define BLACK 0x000000
#define WHITE 0xFFFFFF
#define DGRAY 0x555555
#define LGRAY 0xAAAAAA
#define DEFAULTFONT  "regular"
#define DEFAULTFONTB "bold"
void FillArea(int x, int y, int w, int h, int c);
void DrawLine(int x1, int y1, int x2, int y2, int c);
void DrawPixel(int x, int y, int c);
void DrawRect(int x, int y, int w, int h, int c);
void DrawRectRound(int x, int y, int w, int h, int c, int radius);
void SetClip(int x, int y, int w, int h);
void ClearScreen(void);
void FullUpdate(void);
void PartialUpdate(int x, int y, int w, int h);
void DynamicUpdate(int x, int y, int w, int h);
void DynamicUpdateBW(int x, int y, int w, int h);
ifont *OpenFont(const char *name, int size, int aa);
void CloseFont(ifont *f);
void SetFont(const ifont *f, int color);
char *DrawTextRect(int x, int y, int w, int h, const char *s, int flags);
void DrawString(int x, int y, const char *s);
int StringWidth(const char *s);
int ScreenWidth(void);
int ScreenHeight(void);
void SetPanelType(int t);
void OpenMenu(imenu *m, int pos, int x, int y, iv_menuhandler h);
void Dialog(int icon, const char *title, const char *text, const char *b1, const char *b2, iv_dialoghandler h);
void Message(int icon, const char *title, const char *text, int ms);
void ShowHourglass(void);
void HideHourglass(void);
void SetHardTimer(const char *name, iv_timerproc p, int ms);
void ClearTimer(iv_timerproc p);
void CloseApp(void);
void InkViewMain(iv_handler h);
#endif
