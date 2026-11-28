// Minimal SDL 1.2 API on top of SDL2, for the web (Emscripten) port of Pandora NubNub.
// Game code keeps using SDL 1.2 style calls; key codes are translated back to
// SDL 1.2 values (K1_*) so that key arithmetic and recorded replays keep working.
#pragma once
#include <SDL.h>
#include <stdbool.h>

typedef int SDLKey;

#define SDL_SRCALPHA   0x00010000
#define SDL_HWSURFACE  0
#define SDL_DOUBLEBUF  0
#define SDL_FULLSCREEN 0

// SDL 1.2 key codes
enum {
  K1_BACKSPACE = 8, K1_RETURN = 13, K1_ESCAPE = 27, K1_SPACE = 32,
  K1_COMMA = 44, K1_PERIOD = 46,
  K1_0 = 48, K1_1, K1_2, K1_3, K1_4, K1_5, K1_6, K1_7, K1_8, K1_9,
  K1_a = 97, K1_b, K1_c, K1_d, K1_e, K1_f, K1_g, K1_h, K1_i, K1_j, K1_k, K1_l, K1_m,
  K1_n, K1_o, K1_p, K1_q, K1_r, K1_s, K1_t, K1_u, K1_v, K1_w, K1_x, K1_y, K1_z,
  K1_UP = 273, K1_DOWN = 274, K1_RIGHT = 275, K1_LEFT = 276,
  K1_INSERT = 277, K1_HOME = 278, K1_END = 279, K1_PAGEUP = 280, K1_PAGEDOWN = 281,
  K1_F1 = 282, K1_F2, K1_F3, K1_F4, K1_F5, K1_F6, K1_F7, K1_F8, K1_F9, K1_F10, K1_F11, K1_F12,
  K1_RSHIFT = 303, K1_LSHIFT = 304, K1_RCTRL = 305, K1_LCTRL = 306, K1_RALT = 307, K1_LALT = 308
};

#ifdef __cplusplus
extern "C" {
#endif
SDL_Surface *SDL_SetVideoMode(int w, int h, int bpp, Uint32 flags);
int SDL_Flip(SDL_Surface *s);
SDL_Surface *SDL_DisplayFormat(SDL_Surface *s);
SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *s);
int SDL_SetAlpha(SDL_Surface *s, Uint32 flag, Uint8 alpha);
void SDL_WM_SetCaption(const char *title, const char *icon);
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask);
int compat_PollEvent(SDL_Event *e);
#define SDL_PollEvent compat_PollEvent
#define SDL_SWSURFACE 0
#define SDL_AllocSurface SDL_CreateRGBSurface
// SDL 1.2 blended per-pixel alpha onto 8-bit surfaces; SDL2 ignores the alpha there and copies the
// whole rectangle (menu text would become a solid block in the level map).
int compat_BlitSurface(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect);
#undef SDL_BlitSurface
#define SDL_BlitSurface compat_BlitSurface
#define SDL_SetColors(s, c, first, n) SDL_SetPaletteColors((s)->format->palette, (c), (first), (n))

// web-specific helpers
void web_init_filesystem();
void web_sync_filesystem();
void web_game_exited();
void web_key(int sdl1key, int down);
bool compat_mouse_moved(int *x, int *y);  // true once after the (real) mouse pointer moved
bool web_touch_device();  // phone or tablet (coarse pointer)
bool web_page_hidden();   // tab in the background
#ifdef __cplusplus
}
#endif
