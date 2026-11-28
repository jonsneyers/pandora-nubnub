// SDL 1.2 compatibility layer on SDL2 + browser glue for the web port of Pandora NubNub.
#include "sdl12compat.h"
#undef SDL_PollEvent
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static SDL_Surface *screen = NULL;

// One 800x480 surface; SDL scales the logical size up to the window (smoothly: NubNub is all
// circles and anti-aliased text, and the canvas is usually larger than 800x480).
static int max_w = 0, max_h = 0;
SDL_Surface *SDL_SetVideoMode(int w, int h, int bpp, Uint32 flags) {
  if (!window) {
    max_w = w > 800 ? w : 800;
    max_h = h > 480 ? h : 480;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    window = SDL_CreateWindow("NubNub", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              max_w, max_h, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) return NULL;
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) return NULL;
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, max_w, max_h);
    screen = SDL_CreateRGBSurfaceWithFormat(0, max_w, max_h, 32, SDL_PIXELFORMAT_RGB888);
  }
  if (w > max_w || h > max_h) return NULL;
  screen->w = w;
  screen->h = h;
  SDL_SetClipRect(screen, NULL);
  SDL_RenderSetLogicalSize(renderer, w, h);  // mouse coordinates arrive in w x h too
  return screen;
}

int SDL_Flip(SDL_Surface *s) {
  if (s != screen || !texture) return -1;
  SDL_Rect r = {0, 0, screen->w, screen->h};
  SDL_UpdateTexture(texture, &r, screen->pixels, screen->pitch);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, &r, NULL);
  SDL_RenderPresent(renderer);
#ifdef __EMSCRIPTEN__
  // give the browser a chance to show the frame, even in loops that never call SDL_Delay
  static Uint32 last_yield = 0;
  Uint32 now = SDL_GetTicks();
  if (now - last_yield > 10) { emscripten_sleep(0); last_yield = SDL_GetTicks(); }
#endif
  return 0;
}

int compat_BlitSurface(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect) {
  SDL_BlendMode mode = SDL_BLENDMODE_NONE;
  if (src && dst) SDL_GetSurfaceBlendMode(src, &mode);
  if (!src || !dst || dst->format->BytesPerPixel != 1 || !dst->format->palette ||
      src->format->BytesPerPixel != 4 || !src->format->Amask || mode != SDL_BLENDMODE_BLEND)
    return SDL_UpperBlit(src, srcrect, dst, dstrect);
  // emulate SDL 1.2: blend with the palette color underneath, then take the nearest palette entry
  SDL_Rect sr = srcrect ? *srcrect : SDL_Rect{0, 0, src->w, src->h};
  int dx = dstrect ? dstrect->x : 0, dy = dstrect ? dstrect->y : 0;
  SDL_Rect c = dst->clip_rect;
  if (dx < c.x) { sr.x += c.x - dx; sr.w -= c.x - dx; dx = c.x; }
  if (dy < c.y) { sr.y += c.y - dy; sr.h -= c.y - dy; dy = c.y; }
  if (dx + sr.w > c.x + c.w) sr.w = c.x + c.w - dx;
  if (dy + sr.h > c.y + c.h) sr.h = c.y + c.h - dy;
  if (dstrect) { dstrect->x = dx; dstrect->y = dy; dstrect->w = sr.w > 0 ? sr.w : 0; dstrect->h = sr.h > 0 ? sr.h : 0; }
  if (sr.w <= 0 || sr.h <= 0) return 0;
  SDL_Color *pal = dst->format->palette->colors;
  for (int y = 0; y < sr.h; y++) {
    Uint32 *sp = (Uint32 *)((Uint8 *)src->pixels + (sr.y + y) * src->pitch) + sr.x;
    Uint8 *dp = (Uint8 *)dst->pixels + (dy + y) * dst->pitch + dx;
    for (int x = 0; x < sr.w; x++) {
      Uint8 r, g, b, a;
      SDL_GetRGBA(sp[x], src->format, &r, &g, &b, &a);
      if (a == 0) continue;
      SDL_Color d = pal[dp[x]];
      r = d.r + ((r - d.r) * a) / 255;
      g = d.g + ((g - d.g) * a) / 255;
      b = d.b + ((b - d.b) * a) / 255;
      dp[x] = (Uint8)SDL_MapRGB(dst->format, r, g, b);
    }
  }
  return 0;
}

SDL_Surface *SDL_DisplayFormat(SDL_Surface *s) {
  SDL_Surface *r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGB888, 0);
  if (!r) return r;
  SDL_SetSurfaceBlendMode(r, SDL_BLENDMODE_NONE);
  // the game compares whole pixels with 0xRRGGBB constants: keep the unused byte at 0 like on the Pandora
  for (int y = 0; y < r->h; y++) {
    Uint32 *p = (Uint32 *)((Uint8 *)r->pixels + y * r->pitch);
    for (int x = 0; x < r->w; x++) p[x] &= 0x00FFFFFF;
  }
  return r;
}

SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *s) {
  SDL_Surface *r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
  if (r) SDL_SetSurfaceBlendMode(r, SDL_BLENDMODE_BLEND);
  return r;
}

// SDL 1.2 semantics: per-surface alpha only applies to surfaces without an alpha channel
int SDL_SetAlpha(SDL_Surface *s, Uint32 flag, Uint8 alpha) {
  if (!s) return -1;
  if (!(flag & SDL_SRCALPHA)) {
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    SDL_SetSurfaceAlphaMod(s, 255);
    return 0;
  }
  SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
  if (s->format->Amask == 0) SDL_SetSurfaceAlphaMod(s, alpha);
  return 0;
}

void SDL_WM_SetCaption(const char *title, const char *icon) {
  if (window) SDL_SetWindowTitle(window, title);
}
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask) {
  if (window && icon) SDL_SetWindowIcon(window, icon);
}

#define INJECTED_SCANCODE ((SDL_Scancode)(SDL_NUM_SCANCODES - 1))

static int translate_key(SDL_Keycode k) {
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return K1_RETURN;
  if (k >= 0 && k < 128) return k;  // ASCII keys have the same codes
  switch (k) {
    case SDLK_UP: return K1_UP;
    case SDLK_DOWN: return K1_DOWN;
    case SDLK_RIGHT: return K1_RIGHT;
    case SDLK_LEFT: return K1_LEFT;
    case SDLK_INSERT: return K1_INSERT;
    case SDLK_HOME: return K1_HOME;
    case SDLK_END: return K1_END;
    case SDLK_PAGEUP: return K1_PAGEUP;
    case SDLK_PAGEDOWN: return K1_PAGEDOWN;
    case SDLK_RSHIFT: return K1_RSHIFT;
    case SDLK_LSHIFT: return K1_LSHIFT;
    case SDLK_RCTRL: return K1_RCTRL;
    case SDLK_LCTRL: return K1_LCTRL;
    case SDLK_RALT: return K1_RALT;
    case SDLK_LALT: return K1_LALT;
    default: break;
  }
  if (k >= SDLK_F1 && k <= SDLK_F12) return K1_F1 + (k - SDLK_F1);
  return 0;
}

static int mouse_x = -1, mouse_y = -1;
static bool mouse_moved = false;

bool compat_mouse_moved(int *x, int *y) {
  if (!mouse_moved) return false;
  mouse_moved = false;
  *x = mouse_x;
  *y = mouse_y;
  return true;
}

int compat_PollEvent(SDL_Event *e) {
  while (SDL_PollEvent(e)) {
    switch (e->type) {
      case SDL_MOUSEMOTION:
        if (e->motion.which != SDL_TOUCH_MOUSEID) {
          mouse_x = e->motion.x;
          mouse_y = e->motion.y;
          mouse_moved = true;
        }
        return 1;
      case SDL_KEYDOWN:
      case SDL_KEYUP:
        if (e->key.repeat) continue;  // SDL 1.2 had no key repeat unless enabled
        if (e->key.keysym.scancode == INJECTED_SCANCODE) return 1;
        e->key.keysym.sym = translate_key(e->key.keysym.sym);
        if (!e->key.keysym.sym) continue;
        return 1;
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP:
      case SDL_MOUSEWHEEL:
      case SDL_FINGERDOWN:
      case SDL_FINGERMOTION:
      case SDL_FINGERUP:
      case SDL_JOYDEVICEADDED:
      case SDL_JOYDEVICEREMOVED:
      case SDL_JOYBUTTONDOWN:
      case SDL_JOYBUTTONUP:
      case SDL_JOYAXISMOTION:
      case SDL_QUIT:
        return 1;
      default:
        continue;  // events the game does not know about
    }
  }
  return 0;
}

// on-screen buttons: inject an SDL 1.2 key code
EMSCRIPTEN_KEEPALIVE void web_key(int sdl1key, int down) {
  SDL_Event e;
  SDL_zero(e);
  e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
  e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
  e.key.keysym.sym = sdl1key;
  e.key.keysym.scancode = INJECTED_SCANCODE;
  SDL_PushEvent(&e);
}

// ---- browser glue ----

#ifdef __EMSCRIPTEN__
EM_ASYNC_JS(void, js_init_fs, (), {
  // IDBFS names its database after the mount point, and all the games on sneyers.info share one
  // origin: give each game its own folder (they used to share '/app/save' and overwrite each
  // other's 'savefile'), and keep the path the game uses as a link.
  FS.mkdir('/nubnub-save');
  FS.mount(IDBFS, {}, '/nubnub-save');
  FS.symlink('/nubnub-save', '/app/save');
  await new Promise((resolve) => FS.syncfs(true, (err) => { if (err) console.warn(err); resolve(); }));
  // persist regularly; cheap when nothing changed
  if (!Module.syncTimer) {
    Module.syncTimer = setInterval(() => FS.syncfs(false, () => {}), 3000);
    window.addEventListener('pagehide', () => FS.syncfs(false, () => {}));
  }
});

EM_JS(void, js_game_exited, (), { if (Module.onGameExit) Module.onGameExit(); });
EM_JS(void, js_mark_dirty, (), { FS.syncfs(false, () => {}); });
EM_JS(int, js_touch_device, (), { return matchMedia('(pointer: coarse)').matches ? 1 : 0; });
EM_JS(int, js_page_hidden, (), { return document.hidden ? 1 : 0; });

#endif

void web_init_filesystem() {
#ifdef __EMSCRIPTEN__
  js_init_fs();
#endif
}
void web_game_exited() {
#ifdef __EMSCRIPTEN__
  js_game_exited();
#endif
}
void web_sync_filesystem() {
#ifdef __EMSCRIPTEN__
  js_mark_dirty();
#endif
}

bool web_touch_device() {
#ifdef __EMSCRIPTEN__
  return js_touch_device();
#else
  return false;
#endif
}
bool web_page_hidden() {
#ifdef __EMSCRIPTEN__
  return js_page_hidden();
#else
  return false;
#endif
}
