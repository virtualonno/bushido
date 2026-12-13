#ifndef STORY_SLIDESHOW_H
#define STORY_SLIDESHOW_H

#include "fighter.h"

typedef enum StorySlideshowMode {
    SLIDESHOW_MODE_PROLOGUE = 0,
    SLIDESHOW_MODE_BAD_ENDING = 1
} StorySlideshowMode;

/* Status codes returned by UpdateStorySlideshow() in SLIDESHOW_MODE_PROLOGUE (story_slideshow.c). */
typedef enum StoryPrologueStatus {
    PROLOGUE_STATUS_FINISHED = -1,
    PROLOGUE_STATUS_RUNNING = 0,
    PROLOGUE_STATUS_CUE_INTRO_XA = 1,
    PROLOGUE_STATUS_START_INTRO_XA = 2,
    PROLOGUE_STATUS_STOP_INTRO_XA = 3,
    PROLOGUE_STATUS_START_CHAR_XA = 4
} StoryPrologueStatus;

typedef enum PrologueState {
    PROLOGUE_STATE_CUE_AUDIO = 0,
    PROLOGUE_STATE_WAIT_INTRO = 1,
    PROLOGUE_STATE_INTRO_FADE_IN = 2,
    PROLOGUE_STATE_CARD0_FADE_IN = 3,
    PROLOGUE_STATE_CARD1_FADE_IN = 4,
    PROLOGUE_STATE_CARD2_FADE_IN = 5,
    PROLOGUE_STATE_CARDS_FADE_OUT = 6,
    PROLOGUE_STATE_WIPE_SCROLL = 7,
    PROLOGUE_STATE_WIPE_HOLD = 8,
    PROLOGUE_STATE_FLASH_TO_CHAR = 9,
    PROLOGUE_STATE_CHAR_SUBTITLE_IN = 10,
    PROLOGUE_STATE_CHAR_SUBTITLE_OUT = 11,
    PROLOGUE_STATE_DONE = 12,
    PROLOGUE_STATE_SKIP_FLASH = 13,
    PROLOGUE_STATE_COUNT = 14
} PrologueState;

typedef struct PrologueStateDurations {
    short durations[PROLOGUE_STATE_COUNT];
    short sceneDurations[PLAYABLE_CHARACTER_COUNT][2];
} PrologueStateDurations;

extern PrologueStateDurations gPrologueStateDurations;

void InitStorySlideshow(int mode, char *data, int scene);
int UpdateStorySlideshow(void);
void RequestSkipStoryPrologue(void);

#endif
