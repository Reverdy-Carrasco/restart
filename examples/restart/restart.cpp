// restart: on the COM screen, SHIFT + COM, then SHIFT held for three seconds, restart the unit.
// COM may be let go at once: held into the start, it would open the bootloader.
//
// The countdown is the unit's own power-off notice (screen 82), shown and hidden with the firmware's functions. It
// counts from 0 to 6 by itself, one a second; the pack makes it run twice as fast. Other packs and the base save
// their files when it comes up, as at a power off. The pack paints RESTART? and RELEASE SHIFT TO ABORT over the
// notice's two texts. The restart is the firmware's: it leaves the main loop by the path of a power off, which
// stops the tape and saves it.
//
// The input function may run on the audio thread: it only writes single words. The frame function does the rest.

#include "build_r1_card.h"
#include "words.h"

typedef unsigned int u32;

enum { KEY_COM = 44, SCREEN_COM = 47, FRAME_LEVEL_4 = 40, INPUT_LEVEL_4 = 40 };
enum { FULL = 6 * 1024, RESTART_INTO_OS = 20, RESTART_MS = 250 };

// The power-off notice, in OS 1.7.3.
#define NOTICE_SHOW      ((void (*)(void))0x8fc62fc4u)
#define NOTICE_HIDE      ((void (*)(void))0x8fc62fb0u)
#define NOTICE_SHOWN     (*(volatile unsigned char*)0x84c9b3e4u)
#define NOTICE_TIME      (*(volatile int*)0x84c9b3e8u)               // since it came up, 1024 a second
#define NOTICE_HINT      (*(void* volatile*)(0x84c9b3f4u + 0x1cu))   // the label under the frame
#define LABEL_SET        ((void (*)(void*, const char*))0x8fc3a436u)
#define RESTART          ((void (*)(int, int))0x8c0df868u)

static const char LOG_FILE[] = "op1f/restart.cpp";
static const char STOCK_HINT[] = "com for instant off";
static const unsigned LIGHT = OP1F_COLOUR(0xcd, 0xd0, 0xc2), RED = OP1F_COLOUR(0xe5, 0x28, 0x17), BLACK = OP1F_COLOUR(0, 0, 5);

extern "C" const Op1fCard op1f_card_restart OP1F_NAMED("op1f_card_restart");

// Written by the input function only: the presses of COM that count.
static volatile u32 pressed;

// The frame function's own.
static struct { u32 used, active, leaving; int last; } state;

extern "C" int restart_input(const Op1fInput* e) OP1F_NAMED("restart_input");
extern "C" int restart_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_4 || e->key != (u32)KEY_COM) return 0;
    if (e->what != (u32)OP1F_DOWN_SHIFT || e->screen != (u32)SCREEN_COM) return 0;   // the press that opens the screen does not count
    pressed = pressed + 1u;
    return 0;
}

static void stop(int hide) {
    if (hide) NOTICE_HIDE();
    if (NOTICE_HINT) LABEL_SET(NOTICE_HINT, STOCK_HINT);
    state.active = 0;
    state.used = pressed;
}

extern "C" void restart_frame(const Op1fFrame* now) OP1F_NAMED("restart_frame");
extern "C" void restart_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    u32 press = pressed;
    int held = now->shift && now->screen == (u32)SCREEN_COM && !now->disk;
    if (!state.active) {
        if (press == state.used) return;
        state.used = press;                                    // one press, one countdown
        if (!held || NOTICE_SHOWN) return;                     // the unit's own power off comes first
        NOTICE_SHOW();
        if (NOTICE_HINT) LABEL_SET(NOTICE_HINT, "");
        state.active = 1;
        state.last = 0;
        op1f_log(3, LOG_FILE, 1, "restart: the countdown begins");
        return;
    }
    int time = NOTICE_TIME;
    if (!NOTICE_SHOWN || time < state.last) {                  // the power switch took the notice over
        stop(0);
        if (!state.leaving) op1f_log(3, LOG_FILE, 2, "restart: left to the power switch");
        return;
    }
    time += time - state.last;                                 // twice as fast: 0 to 6 in three seconds
    NOTICE_TIME = time;
    state.last = time;
    if (now->canvas != 0) {
        op1f_paint_box(now->canvas, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, RED);
        op1f_paint_mask(now->canvas, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, TITLE, TITLE_W, LIGHT);
        op1f_paint_box(now->canvas, HINT_X, HINT_Y, HINT_W, HINT_H, LIGHT);
        op1f_paint_mask(now->canvas, HINT_X, HINT_Y, HINT_W, HINT_H, HINT, HINT_W, BLACK);
    }
    if (state.leaving) return;
    if (!held) {
        stop(1);
        op1f_log(3, LOG_FILE, 3, "restart: let go, nothing done");
    } else if (time >= (int)FULL) {
        state.leaving = 1;
        op1f_log(3, LOG_FILE, 4, "restart: the unit starts again");
        RESTART(RESTART_INTO_OS, RESTART_MS);
    }
}
