#include "webui.h"
#include "SDL_gfx/SDL_gfxPrimitives.h"
#include <math.h>

#define GW 800
#define GH 480
#define NUB_RADIUS 70      // drag this far (game pixels) for a full nub deflection
#define TAP_SLOP 12        // a press that moves less than this...
#define TAP_TIME 400       // ...and is released within this many ms is a tap
#define KEY_NUB 24000      // a key gives the same push as the arrow keys did on the Pandora
#define PAD_DEADZONE 5000

// ---- pointers (fingers and the mouse) ----

struct Ptr {
  bool active;
  bool mouse;
  SDL_FingerID id;
  int role;            // 0/1: nub, 2+b: on-screen button b
  float ox, oy, x, y;  // origin and current position (game pixels)
  Uint32 t0;
  bool moved;
};
#define MAXPTR 6
static Ptr ptr[MAXPTR];
static Uint32 last_touch = 0;
static bool touch_seen = false;

#define MAXACT 16
static WebAction act[MAXACT];
static int nact = 0;
static void push(int type, int button, int x, int y) {
  if (nact < MAXACT) act[nact++] = WebAction{type, button, x, y};
}
bool webui_action(WebAction *a) {
  if (!nact) return false;
  *a = act[0];
  for (int i = 1; i < nact; i++) act[i - 1] = act[i];
  nact--;
  return true;
}

static SDL_Rect button_rect(int b) {
  switch (b) {
    case WB_L:    return SDL_Rect{12, 82, 64, 52};
    case WB_R:    return SDL_Rect{GW - 12 - 64, 62, 64, 52};
    case WB_MENU: return SDL_Rect{GW / 2 - 30, GH - 50, 60, 42};
  }
  return SDL_Rect{0, 0, 0, 0};
}
bool webui_button_hit(int b, int x, int y) {
  SDL_Rect r = button_rect(b);
  const int m = 8;  // be generous with fingers
  return x >= r.x - m && x < r.x + r.w + m && y >= r.y - m && y < r.y + r.h + m;
}

static Ptr *find(bool mouse, SDL_FingerID id) {
  for (int i = 0; i < MAXPTR; i++)
    if (ptr[i].active && ptr[i].mouse == mouse && (mouse || ptr[i].id == id)) return &ptr[i];
  return NULL;
}

static void press(bool mouse, SDL_FingerID id, float x, float y, int buttons) {
  Ptr *p = find(mouse, id);
  if (!p)
    for (int i = 0; i < MAXPTR; i++)
      if (!ptr[i].active) { p = &ptr[i]; break; }
  if (!p) return;
  p->active = true;
  p->mouse = mouse;
  p->id = id;
  p->ox = p->x = x;
  p->oy = p->y = y;
  p->t0 = SDL_GetTicks();
  p->moved = false;
  p->role = x < GW / 2 ? 0 : 1;
  for (int b = WB_L; b < WB_COUNT; b++)
      if ((buttons & (1 << b)) && webui_button_hit(b, (int)x, (int)y)) {
        p->role = 2 + b;
        push(WA_BUTTON_DOWN, b, (int)x, (int)y);
        return;
      }
  // a new finger on a side takes over that nub
  for (int i = 0; i < MAXPTR; i++)
    if (&ptr[i] != p && ptr[i].active && ptr[i].role == p->role) ptr[i].active = false;
}

static void move(bool mouse, SDL_FingerID id, float x, float y) {
  Ptr *p = find(mouse, id);
  if (!p) return;
  p->x = x;
  p->y = y;
  if (fabsf(x - p->ox) > TAP_SLOP || fabsf(y - p->oy) > TAP_SLOP) p->moved = true;
}

static void release(bool mouse, SDL_FingerID id) {
  Ptr *p = find(mouse, id);
  if (!p) return;
  p->active = false;
  if (p->role >= 2) push(WA_BUTTON_UP, p->role - 2, (int)p->x, (int)p->y);
  else if (!p->moved && SDL_GetTicks() - p->t0 < TAP_TIME) push(WA_TAP, 0, (int)p->ox, (int)p->oy);
}

// ---- keys and gamepads ----

static bool nubkey[8];  // W A S D, up left down right
static int nubkey_index(int k1) {
  switch (k1) {
    case K1_w: return 0; case K1_a: return 1; case K1_s: return 2; case K1_d: return 3;
    case K1_UP: return 4; case K1_LEFT: return 5; case K1_DOWN: return 6; case K1_RIGHT: return 7;
  }
  return -1;
}
void webui_nub_key(int k1, bool down) {
  int i = nubkey_index(k1);
  if (i >= 0) nubkey[i] = down;
}

#define MAXPAD 4
static SDL_Joystick *pad[MAXPAD];

static void pad_added(int index) {
  for (int i = 0; i < MAXPAD; i++)
    if (!pad[i]) {
      pad[i] = SDL_JoystickOpen(index);
      return;
    }
}
static void pad_removed(SDL_JoystickID id) {
  for (int i = 0; i < MAXPAD; i++)
    if (pad[i] && SDL_JoystickInstanceID(pad[i]) == id) {
      SDL_JoystickClose(pad[i]);
      pad[i] = NULL;
    }
}
static int pad_axis(int axis) {
  int best = 0;
  for (int i = 0; i < MAXPAD; i++) {
    if (!pad[i] || SDL_JoystickNumAxes(pad[i]) <= axis) continue;
    int v = SDL_JoystickGetAxis(pad[i], axis);
    if (abs(v) > abs(best)) best = v;
  }
  if (abs(best) < PAD_DEADZONE) return 0;
  // rescale so that just outside the dead zone is a small push
  return (best > 0 ? 1 : -1) * (abs(best) - PAD_DEADZONE) * 32767 / (32767 - PAD_DEADZONE);
}

// ---- events ----

bool webui_event(const SDL_Event &e, int buttons) {
  switch (e.type) {
    case SDL_FINGERDOWN:
      last_touch = SDL_GetTicks();
      touch_seen = true;
      press(false, e.tfinger.fingerId, e.tfinger.x * GW, e.tfinger.y * GH, buttons);
      return true;
    case SDL_FINGERMOTION:
      last_touch = SDL_GetTicks();
      move(false, e.tfinger.fingerId, e.tfinger.x * GW, e.tfinger.y * GH);
      return true;
    case SDL_FINGERUP:
      last_touch = SDL_GetTicks();
      release(false, e.tfinger.fingerId);
      return true;
    case SDL_MOUSEBUTTONDOWN:
      // ignore mouse events made up from touches
      if (e.button.which == SDL_TOUCH_MOUSEID || SDL_GetTicks() - last_touch < 1000) return true;
      if (e.button.button == SDL_BUTTON_LEFT) press(true, 0, e.button.x, e.button.y, buttons);
      return true;
    case SDL_MOUSEMOTION:
      if (e.motion.which == SDL_TOUCH_MOUSEID) return true;
      move(true, 0, e.motion.x, e.motion.y);
      return true;
    case SDL_MOUSEBUTTONUP:
      if (e.button.which == SDL_TOUCH_MOUSEID || SDL_GetTicks() - last_touch < 1000) return true;
      if (e.button.button == SDL_BUTTON_LEFT) release(true, 0);
      return true;
    case SDL_JOYDEVICEADDED:
      pad_added(e.jdevice.which);
      return true;
    case SDL_JOYDEVICEREMOVED:
      pad_removed(e.jdevice.which);
      return true;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
      push(e.type == SDL_JOYBUTTONDOWN ? WA_PAD_DOWN : WA_PAD_UP, e.jbutton.button, 0, 0);
      return true;
    case SDL_JOYAXISMOTION:
      return true;
  }
  return false;
}

void webui_nub(int n, int *x, int *y) {
  // a finger or the mouse on that half of the screen
  for (int i = 0; i < MAXPTR; i++)
    if (ptr[i].active && ptr[i].role == n) {
      float dx = (ptr[i].x - ptr[i].ox) / NUB_RADIUS, dy = (ptr[i].y - ptr[i].oy) / NUB_RADIUS;
      float d = sqrtf(dx * dx + dy * dy);
      if (d > 1) { dx /= d; dy /= d; }
      *x = (int)(dx * 32767);
      *y = (int)(dy * 32767);
      return;
    }
  // keys
  const bool *k = &nubkey[4 * n];
  int kx = (k[3] - k[1]) * KEY_NUB, ky = (k[2] - k[0]) * KEY_NUB;
  if (kx || ky) { *x = kx; *y = ky; return; }
  // gamepad: left stick, right stick
  *x = pad_axis(2 * n);
  *y = pad_axis(2 * n + 1);
}

bool webui_nub_active() {
  int x, y;
  for (int n = 0; n < 2; n++) {
    webui_nub(n, &x, &y);
    if (x || y) return true;
  }
  return false;
}

bool webui_touch_seen() { return touch_seen; }

// ---- drawing ----

void webui_draw_nubs(SDL_Surface *s) {
  for (int i = 0; i < MAXPTR; i++) {
    Ptr &p = ptr[i];
    if (!p.active || p.role > 1 || !p.moved) continue;
    float dx = p.x - p.ox, dy = p.y - p.oy, d = sqrtf(dx * dx + dy * dy);
    if (d > NUB_RADIUS) { dx *= NUB_RADIUS / d; dy *= NUB_RADIUS / d; }
    // the colors of the ends of the NubNub that the nub moves: red (left), green (right)
    Uint8 r = p.role ? 120 : 255, g = p.role ? 255 : 120, b = 120;
    aacircleRGBA(s, (Sint16)p.ox, (Sint16)p.oy, NUB_RADIUS, r, g, b, 110);
    filledCircleRGBA(s, (Sint16)p.ox, (Sint16)p.oy, 4, r, g, b, 110);
    filledCircleRGBA(s, (Sint16)(p.ox + dx), (Sint16)(p.oy + dy), 18, r, g, b, 90);
    aacircleRGBA(s, (Sint16)(p.ox + dx), (Sint16)(p.oy + dy), 18, r, g, b, 200);
  }
}

void webui_draw_button(SDL_Surface *s, Text *t, int b, bool lit) {
  SDL_Rect r = button_rect(b);
  int x2 = r.x + r.w - 1, y2 = r.y + r.h - 1, cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  roundedBoxRGBA(s, r.x, r.y, x2, y2, 12, lit ? 200 : 0, 0, 0, lit ? 170 : 90);
  roundedRectangleRGBA(s, r.x, r.y, x2, y2, 12, 255, 255, 200, lit ? 255 : 140);
  SDL_Color c = {255, 255, lit ? (Uint8)50 : (Uint8)200};
  if (b == WB_L) t->drawtext_cc("L", s, cx, cy, c, t->normal);
  else if (b == WB_R) t->drawtext_cc("R", s, cx, cy, c, t->normal);
  else
    for (int i = -1; i <= 1; i++) boxRGBA(s, cx - 12, cy + 8 * i - 2, cx + 12, cy + 8 * i + 1, c.r, c.g, c.b, 230);
}

void webui_arrow(SDL_Surface *s, int dir, int cx, int cy, int r, bool enabled) {
  filledCircleRGBA(s, cx, cy, r, 0, 0, 0, enabled ? 110 : 40);
  aacircleRGBA(s, cx, cy, r, 255, 255, 200, enabled ? 200 : 60);
  int h = r / 2, t = r / 3, o = dir == ARROW_LEFT ? -1 : 1;
  if (dir == ARROW_LEFT) filledTrigonRGBA(s, cx + t + o, cy - h, cx + t + o, cy + h, cx - h + o, cy, 255, 255, 200, enabled ? 230 : 70);
  else filledTrigonRGBA(s, cx - t + o, cy - h, cx - t + o, cy + h, cx + h + o, cy, 255, 255, 200, enabled ? 230 : 70);
}
