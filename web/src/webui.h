// Input for the web port of Pandora NubNub: the Pandora's two analog nubs and shoulder buttons
// become virtual nubs (a finger or mouse drag on the left or right half of the screen),
// keys (WASD and the arrow keys) and the sticks of a gamepad.
#ifndef WEBUI_H
#define WEBUI_H
#include "sdl12compat.h"
#include "text.h"

// on-screen buttons (only during play)
enum { WB_NONE = 0, WB_L, WB_R, WB_MENU, WB_COUNT };

// What a pointer press, release or tap means; the caller decides what to do with it.
struct WebAction {
  int type;    // WA_NONE, WA_BUTTON_DOWN, WA_BUTTON_UP, WA_TAP, WA_PAD_DOWN, WA_PAD_UP
  int button;  // on-screen button (WB_*) or gamepad button (standard mapping)
  int x, y;    // for WA_TAP (game coordinates)
};
enum { WA_NONE = 0, WA_BUTTON_DOWN, WA_BUTTON_UP, WA_TAP, WA_PAD_DOWN, WA_PAD_UP };

// feed every SDL event; returns true if it was consumed. 'buttons' is a bit mask (1 << WB_*) of
// the on-screen buttons that are visible
bool webui_event(const SDL_Event &e, int buttons);
// next pending action, or false
bool webui_action(WebAction *a);
// a key that moves a nub (WASD, arrows): call on press and release
void webui_nub_key(int k1, bool down);
// current value of nub 0 (left) or 1 (right), as a Pandora nub axis (-32767..32767)
void webui_nub(int n, int *x, int *y);
// true if any nub input is currently active
bool webui_nub_active();
// has the player used a touch screen in this session
bool webui_touch_seen();

// drawing
void webui_draw_nubs(SDL_Surface *s);
void webui_draw_button(SDL_Surface *s, Text *t, int b, bool lit);
bool webui_button_hit(int b, int x, int y);
void webui_arrow(SDL_Surface *s, int dir, int cx, int cy, int r, bool enabled);
#define ARROW_LEFT 0
#define ARROW_RIGHT 1

#endif
