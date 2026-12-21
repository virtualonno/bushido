#ifndef MENU_UI_H
#define MENU_UI_H

#include "sprite2d.h"

/* DrawAnalogControllerMenu flags. */
#define ANALOG_MENU_FLAG_ROW_RUMBLE 0x01
#define ANALOG_MENU_FLAG_ROW_STICKS 0x02
#define ANALOG_MENU_FLAG_RUMBLE_ON  0x04
#define ANALOG_MENU_FLAG_RUMBLE_OFF 0x08
#define ANALOG_MENU_FLAG_P1_ANALOG  0x10
#define ANALOG_MENU_FLAG_P2_ANALOG  0x20

void LoadAnalogControllerAssets(void *loadBuffer);
void DrawAnalogControllerMenu(int flags, int p1LeftX, int p1LeftY, int p1RightX, int p1RightY,
                              int p2LeftX, int p2LeftY, int p2RightX, int p2RightY);

/* Ending credits roll. */
void InitCreditsRoll(void);
int UpdateAndDrawCreditsRoll(void);

/* Full-screen menu gradient backdrop. */
typedef enum MenuGradientPaletteId {
    MENU_GRADIENT_PALETTE_RED_YELLOW = 0,
    MENU_GRADIENT_PALETTE_BLACK = 1,
    MENU_GRADIENT_PALETTE_COUNT = 2
} MenuGradientPaletteId;

void InitMenuGradientBackdrop(int palette);
void SubmitMenuGradientBackdrop(void);

/* Main menu, options screen, boot splash, and movie theater UI. */
int UpdateAndDrawMainMenu(int move, int confirm, int analog);
void SetMenuSpriteListYAndHeight(TexturedRectEntry *spriteList, int height, int y);
void InitMainMenu(int initialIndex);

void LoadOptionsMenuAssets(void);
void DrawAutoSaveErrorOverlay(void);
void DrawOptionsMenu(int selectedRow, short **optionValues, int msgIndex, int confirmSelection);

void PlayBootSplashScreen(void);

void DrawMovieTheaterMenu(int selection, int options, int enabled);
void LoadMovieTheaterAssets(void);
void LoadMovieSubtitleBank(void *buffer);
void ResetFramePacketCursor(void);

#endif
