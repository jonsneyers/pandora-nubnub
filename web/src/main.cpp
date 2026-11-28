#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#ifndef __EMSCRIPTEN__
#include <argp.h>
#include <signal.h>
#include <execinfo.h>
#else
#include <unistd.h>
#endif

#include "SDL.h"
#include "SDL_image.h"
#include "SDL_gfx/SDL_framerate.h"
#include "util.h"
#include "game.h"
#include "draw.h"
#include "text.h"
#include "menu.h"
#include "sound.h"
#include "webui.h"

//#define DELAY (1000/FPS)


SDL_Surface *Screen = NULL;
SDL_Joystick *nub0 = NULL;
SDL_Joystick *nub1 = NULL;
Game *game = NULL;
Game *game2 = NULL;
Draw *draw = NULL;
Draw *draw2 = NULL;
Sound *sound = NULL;
Text *text = NULL;
Menu *menu = NULL;
int nub0idx=0;
int nub1idx=0;


bool paused=false;
bool keydown[500];
bool makescreenshot=false;
bool inmenu=true;
int no_auto=0;
#define NO_AUTO_DELAY 60

bool invert_L1 = false;
bool invert_R1 = false;

#ifdef __EMSCRIPTEN__
#define SAVEDIR "save/"
#else
#define SAVEDIR ""
#endif
void save() {
	FILE *fp = fopen(SAVEDIR "hiscore", "w+");
	if (fp) {
	    fprintf(fp, "%d\n", game->top_score);
	    fclose(fp);
	}
	else {
		printf("Unable to write highscore file!\n");
	}
	fp = fopen(SAVEDIR "settings", "w+");
	if (fp) {
#ifdef __EMSCRIPTEN__
	    fprintf(fp, "103   // NubNub version (web)\n");
#else
	    fprintf(fp, "102   // NubNub version\n");
#endif
	    fprintf(fp, "%d  // Max level reached\n", game->max_level);
	    fprintf(fp, "%d  // Graphics detail (0 = lowest, 10 = highest)\n", draw->detail);
	    fprintf(fp, "%d  // Left shoulder button mode\n", menu->lmode);
	    fprintf(fp, "%d  // Right shoulder button mode\n", menu->rmode);
	    fclose(fp);
	}
	else {
		printf("Unable to write settings file!\n");
	}
	web_sync_filesystem();
}
#ifdef __EMSCRIPTEN__
#define DEFAULT_DETAIL 10   // browsers have no trouble with full detail
#else
#define DEFAULT_DETAIL 8
#endif
void load() {
	FILE *fp = fopen(SAVEDIR "hiscore", "r");
	char buff[100];
	if (fp) {
	    fgets(buff, 100, fp);
	    game->top_score = strtol(buff,NULL,10);
	    fclose(fp);
	}
	fp = fopen(SAVEDIR "settings", "r");
	if (fp) {
	    fgets(buff, 100, fp);
	    int sv = strtol(buff,NULL,10);
	    if (sv > 103 || sv < 101) throw Exiter("Invalid settings version");
	    fgets(buff, 100, fp);
	    game->max_level = strtol(buff,NULL,10);
	    if (sv > 101) {
	      fgets(buff, 100, fp);
	      draw->detail = strtol(buff,NULL,10);
	      fgets(buff, 100, fp);
	      menu->lmode = strtol(buff,NULL,10);
	      fgets(buff, 100, fp);
	      menu->rmode = strtol(buff,NULL,10);
#ifdef __EMSCRIPTEN__
	      // full detail is no problem in a browser: upgrade the Pandora default of the first web build
	      if (sv < 103) draw->detail = 10;
#endif
	    } else {
	      draw->detail = DEFAULT_DETAIL;
	      menu->lmode = 0;
	      menu->rmode = 0;
	    }
	    fclose(fp);
	} else {
	    game->max_level = 1;
	    draw->detail = DEFAULT_DETAIL;
	    menu->lmode = 0;
	    menu->rmode = 0;
	    // on a touch screen, holding a button with a thumb that is also steering is awkward:
	    // make the L and R buttons toggles
	    if (web_touch_device()) menu->lmode = menu->rmode = 2;
	}
	menu->gfxdetail = draw2->detail = draw->detail;
	
}


#define SCALE 4
void do_nub(int index) {
   Game *g = (inmenu?game2:game);
#ifdef __EMSCRIPTEN__
   // virtual nubs: touch, mouse, keys or gamepad
   int nx, ny;
   webui_nub(index, &nx, &ny);
   if (index == 0) { g->dx1 = nx/SCALE; g->dy1 = ny/SCALE; }
   else { g->dx2 = nx/SCALE; g->dy2 = ny/SCALE; }
   if (nx||ny) no_auto=NO_AUTO_DELAY;
   return;
#endif
   if (index == nub0idx) {
	int x=SDL_JoystickGetAxis(nub0,0)/SCALE;
	int y=SDL_JoystickGetAxis(nub0,1)/SCALE;
	g->dx1 = x;
	g->dy1 = y;
	if (x||y) no_auto=NO_AUTO_DELAY;
   } else if (index == nub1idx) {
	int x=SDL_JoystickGetAxis(nub1,0)/SCALE;
	int y=SDL_JoystickGetAxis(nub1,1)/SCALE;
	g->dx2 = x;
	g->dy2 = y;
	if (x||y) no_auto=NO_AUTO_DELAY;
   }
}


void go_to_menu() {
    if (!inmenu) save();
    inmenu=true;
    if (paused) { sound->unmute(); paused=false; }
    sound->mute_sound();
}
void menu_action() {
      if (menu->submenu != 0) {
        if (menu->submenu == 3 && menu->pos != 3) return;
        if (menu->submenu == 3) save();
        menu->pos = menu->submenu;
        menu->submenu = 0;
        return;
      }

      switch (menu->pos) {
	case 0: inmenu=false;
		sound->unmute();
		if (!menu->playing) {
		    sound->stopmusic(1000);
		    game->begin();
		    game->level = menu->level;
		    game->init();
		}
		menu->playing=true;
		break;
	case 1: if (menu->playing) {game->begin(); menu->playing=false; menu->pos=0; sound->playmusic(MENUMUSIC);}
		else {menu->submenu=1;}
		break;
	case 2: menu->submenu=2;
		break;
	case 3: menu->submenu=3;
		break;
	case 4: throw Exiter("Quit");
	default: break;
      }
}

#ifdef __EMSCRIPTEN__
// ---- web port: clicks and taps in the menus ----
#define LEVEL_ARROW_Y 184
#define LEVEL_ARROW_DX 128
#define GFX_ARROW_Y 248
#define GFX_ARROW_DX 190
static bool level_arrows() { return menu->submenu==0 && menu->pos==0 && !menu->playing && game->max_level > 1; }
static bool near(int x, int y, int cx, int cy, int r) { return (x-cx)*(x-cx) + (y-cy)*(y-cy) <= r*r; }
void do_key(int k, int down);
static void menu_click(int x, int y) {
    if (menu->submenu == 1 || menu->submenu == 2) { menu_action(); return; }  // credits, help: back
    if (menu->submenu == 0) {
      if (level_arrows()) {
        if (near(x,y,400-LEVEL_ARROW_DX,LEVEL_ARROW_Y,26)) { do_key(K1_LEFT,1); do_key(K1_LEFT,0); return; }
        if (near(x,y,400+LEVEL_ARROW_DX,LEVEL_ARROW_Y,26)) { do_key(K1_RIGHT,1); do_key(K1_RIGHT,0); return; }
      }
      if (abs(x-400) > 230) return;
      int i = (y - 140 + 37) / 74;
      if (y < 140-37 || i < 0 || i > 4) return;
      menu->pos = i;
      menu_action();
      return;
    }
    if (menu->submenu == 3) {
      int i = (y - 124 + 31) / 62;
      if (y < 124-40 || i < 0 || i > 3) return;
      if (menu->pos != i) { menu->ppos = menu->pos; menu->pos = i; menu->dpos = 100; }
      if (i == 0 || i == 1) {
        int c = x < 300 ? 0 : x < 500 ? 1 : 2;
        if (i == 0) menu->lmode = c; else menu->rmode = c;
        invert_L1 = invert_R1 = false;
      } else if (i == 2) {
        do_key(x < 400 ? K1_LEFT : K1_RIGHT, 1);
      } else {
        menu_action();
      }
    }
}
static int visible_buttons() {
    if (inmenu || paused) return 0;
    int b = 1 << WB_MENU;
    if (web_touch_device() || webui_touch_seen()) b |= (1 << WB_L) | (1 << WB_R);
    return b;
}
static void web_overlay() {
    if (inmenu) {
      if (level_arrows()) {
        webui_arrow(Screen, ARROW_LEFT, 400-LEVEL_ARROW_DX, LEVEL_ARROW_Y, 15, true);
        webui_arrow(Screen, ARROW_RIGHT, 400+LEVEL_ARROW_DX, LEVEL_ARROW_Y, 15, true);
      }
      if (menu->submenu == 3) {
        webui_arrow(Screen, ARROW_LEFT, 400-GFX_ARROW_DX, GFX_ARROW_Y, 17, menu->gfxdetail > 0);
        webui_arrow(Screen, ARROW_RIGHT, 400+GFX_ARROW_DX, GFX_ARROW_Y, 17, menu->gfxdetail < 10);
      }
    } else {
      int b = visible_buttons();
      bool lit_l = (menu->lmode == 2 ? invert_L1 : keydown[K1_RSHIFT]);
      bool lit_r = (menu->rmode == 2 ? invert_R1 : keydown[K1_RCTRL]);
      if (b & (1 << WB_L)) webui_draw_button(Screen, text, WB_L, lit_l);
      if (b & (1 << WB_R)) webui_draw_button(Screen, text, WB_R, lit_r);
      if (b & (1 << WB_MENU)) webui_draw_button(Screen, text, WB_MENU, false);
    }
    webui_draw_nubs(Screen);
}
#endif
static void menu_action_back() {
    if (menu->submenu == 3) menu->pos = 3;
    menu_action();
}
void do_key(int k, int down) {
    if (down) {
#ifndef __EMSCRIPTEN__
      if (k == K1_s ) makescreenshot=true;
      if (menu->lmode < 2 && (k == K1_1 || k == K1_q)) menu->lmode = (menu->lmode+1)%2;
      if (menu->rmode < 2 && (k == K1_BACKSPACE || k == K1_p)) menu->rmode = (menu->rmode+1)%2;
#endif
      if (menu->lmode==2 && k == K1_RSHIFT) { invert_L1 = !invert_L1; }
      if (menu->rmode==2 && k == K1_RCTRL) { invert_R1 = !invert_R1; }
    }

    keydown[k]=down;
    if (inmenu) {
      if (!down) return;
      switch (k) {
        case K1_UP: menu->move(-1); break;
        case K1_DOWN: menu->move(1); break;
        case K1_LEFT:
        case K1_RIGHT:
        case K1_RSHIFT:
        case K1_RCTRL:
		if (menu->pos==0 && !menu->playing && menu->submenu==0) {
		    if (k == K1_LEFT) menu->level--;
		    if (k == K1_RIGHT) menu->level++;
		    if (menu->level < 1) menu->level = game->max_level;
		    if (menu->level > game->max_level) menu->level = 1;
		    if (k == K1_RSHIFT) menu->level -= 10;
		    if (k == K1_RCTRL) menu->level += 10;
		    clip(menu->level,1,game->max_level);
		} else if (menu->submenu==3) {
		    int delta = 0;
		    if (k == K1_LEFT) delta = -1;
		    if (k == K1_RIGHT) delta = 1;
		    switch (menu->pos) {
			case 0: menu->lmode += delta; clip(menu->lmode,0,2); break;
			case 1: menu->rmode += delta; clip(menu->rmode,0,2); break;
			case 2: menu->gfxdetail += delta; clip(menu->gfxdetail,0,10);
			        draw->detail = draw2->detail = menu->gfxdetail; break;
			default: break;
		    }
		}
		break;
        case K1_RETURN:
        case K1_END:
        case K1_HOME:
        case K1_PAGEDOWN:
        case K1_PAGEUP:
		menu_action();
		break;
	case K1_SPACE:
	case K1_LCTRL:
		if (menu->submenu) menu_action_back();
		else if (menu->playing) { inmenu=false; sound->unmute(); }
		break;
#ifdef __EMSCRIPTEN__
	case K1_ESCAPE:  // back, or resume; there is a Quit item in the menu
		if (menu->submenu) menu_action_back();
		else if (menu->playing) { inmenu=false; sound->unmute(); }
		break;
#else
	case K1_ESCAPE: throw Exiter("Pressed ESC");
#endif
        default: break;
      }
    } else {
//      if (k == K1_z && down) { game->level--; game->init(); }
//      if (k == K1_x && down) { game->level++; game->init(); }
      if (k == K1_LALT && down) { paused = !paused; if (paused) {sound->mute();} else {sound->unmute();} }
      if ((k == K1_ESCAPE || k == K1_SPACE ||
          k == K1_LCTRL) && down) go_to_menu();
    }
}
#ifdef __EMSCRIPTEN__
// The keyboard on the web: WASD = left nub, arrow keys = right nub, Q or left Shift = L shoulder,
// E or right Shift = R shoulder, P = pause. Internally the game keeps the Pandora codes
// (right Shift = L, right Ctrl = R, left Alt = pause).
static void key_event(int k, int down) {
    webui_nub_key(k, down);
    switch (k) {
      case K1_w: case K1_a: case K1_s: case K1_d: return;
      case K1_q: case K1_LSHIFT: k = K1_RSHIFT; break;
      case K1_e: case K1_RSHIFT: k = K1_RCTRL; break;
      case K1_p: k = K1_LALT; break;
      default: break;
    }
    do_key(k, down);
}
// on-screen buttons and gamepad buttons
static void web_action(const WebAction &a) {
    switch (a.type) {
      case WA_TAP:
        if (inmenu) menu_click(a.x, a.y);
        else if (paused) { paused = false; sound->unmute(); }
        break;
      case WA_BUTTON_DOWN:
      case WA_BUTTON_UP: {
        int down = a.type == WA_BUTTON_DOWN;
        if (a.button == WB_L) do_key(K1_RSHIFT, down);
        if (a.button == WB_R) do_key(K1_RCTRL, down);
        if (a.button == WB_MENU && down && !inmenu) go_to_menu();
        break;
      }
      case WA_PAD_DOWN:
      case WA_PAD_UP: {
        // standard gamepad layout
        int down = a.type == WA_PAD_DOWN, k = 0;
        switch (a.button) {
          case 4: case 6: k = K1_RSHIFT; break;   // left bumper / trigger: L
          case 5: case 7: k = K1_RCTRL; break;    // right bumper / trigger: R
          case 0: k = K1_RETURN; break;           // A
          case 1: case 8: k = K1_ESCAPE; break;   // B, Back
          case 9: k = inmenu ? K1_RETURN : K1_LALT; break;  // Start: pause
          case 12: k = K1_UP; break;
          case 13: k = K1_DOWN; break;
          case 14: k = K1_LEFT; break;
          case 15: k = K1_RIGHT; break;
        }
        if (k) do_key(k, down);
        break;
      }
    }
}
#endif
#define KEYSCALE 6000
void do_held_keys() {
    if (inmenu) {
      game2->mode =  (menu->lmode == 2 ? invert_L1 : menu->lmode ^ keydown[K1_RSHIFT]);
      game2->split =  (menu->rmode == 2 ? invert_R1 : menu->rmode ^ keydown[K1_RCTRL]);
    } else {
      game->mode =  (menu->lmode == 2 ? invert_L1 : menu->lmode ^ keydown[K1_RSHIFT]);
      game->split =  (menu->rmode == 2 ? invert_R1 : menu->rmode ^ keydown[K1_RCTRL]);
    }
    do_nub(0);
    do_nub(1);
    if (inmenu) return;
#ifdef __EMSCRIPTEN__
    return;  // the keys are virtual nubs (webui)
#endif

    for (int k=0; k<500; k++) {
	if (keydown[k]) {
	    switch (k) {
		case K1_UP: game->dy1=-KEYSCALE; break;
		case K1_DOWN: game->dy1=KEYSCALE; break;
		case K1_LEFT: game->dx1=-KEYSCALE; break;
		case K1_RIGHT: game->dx1=KEYSCALE; break;
		case K1_PAGEUP: game->dy2=-KEYSCALE; break;
		case K1_PAGEDOWN: game->dy2=KEYSCALE; break;
		case K1_HOME: game->dx2=-KEYSCALE; break;
		case K1_END: game->dx2=KEYSCALE; break;
		
		default: break;
	    }
	}
    }
}

FPSmanager fpsm;
int cfps = 0;
Uint32 ticks_fps_counter = 0;
int frames = 0;
int dropped = 0;
void setFPS(int fps) {
    if (cfps != fps) {
	SDL_setFramerate(&fpsm, fps);
	cfps = fps;
        frames = 0;
        dropped = 0;
        ticks_fps_counter = SDL_GetTicks();
    }
}
void mainloop() {
    SDL_Event event;

    bool dropnext = false;
    int fp100s;
    int realfp100s;
    int screenshotnb=0;
    bool even = false;

    SDL_initFramerate(&fpsm);
    setFPS(FPS);
    ticks_fps_counter = SDL_GetTicks();

    while(1) {
      do_held_keys();
      while(SDL_PollEvent(&event)) {
#ifdef __EMSCRIPTEN__
	if (webui_event(event, visible_buttons())) continue;
	switch (event.type) {
		case SDL_KEYDOWN:
			key_event(event.key.keysym.sym,1);
			break;
		case SDL_KEYUP:
			key_event(event.key.keysym.sym,0);
			break;
	}
	if (event.type != SDL_QUIT) continue;
#endif
	switch (event.type) {
		case SDL_KEYDOWN:
			do_key(event.key.keysym.sym,1);
			break;
		case SDL_KEYUP:
			do_key(event.key.keysym.sym,0);
//			throw Exiter("Close button of window clicked");
			break;
		case SDL_JOYAXISMOTION:
//			printf("move %i on axis %i to pos %i\n",event.jaxis.which,event.jaxis.axis,event.jaxis.value);
			do_nub(event.jaxis.which);
			break;

		case SDL_QUIT:
			throw Exiter("Close button of window clicked");
//		default: printf("Unknown event: %i\n",event.type);
	}
      }
#ifdef __EMSCRIPTEN__
      {
        WebAction a;
        while (webui_action(&a)) web_action(a);
      }
      // the tab went to the background: pause by going to the menu
      if (!inmenu && web_page_hidden()) go_to_menu();
      // keep the progress (level reached, top score) also when the tab is just closed
      static int saved_level = 0;
      if (!inmenu && game->level != saved_level) { saved_level = game->level; save(); }
#endif
      if (game->gameover) {
        game->begin();
        menu->playing = false;
        go_to_menu();
        sound->playmusic(MENUMUSIC);
      }
      if (inmenu) {
        if (!menu->playing) {
	    if (menu->submenu != 2 && no_auto==0) game2->autostep();
	    if (no_auto>0) no_auto--;
	    game2->step();
	    game2->o[1].clear();
	    game2->o[2].clear();
	    if (!dropnext) draw2->draw_bare();
	}
        if (!dropnext) draw->draw_menubg(menu->playing,menu->submenu==0);
        if (!dropnext) menu->draw();
      } else if (!paused) {
        game->step();
        if (game->fast_level() && !game->newlevel) game->step();
        if (game->slow_level()) {
	    setFPS(FPS/2);
	} else
	    setFPS(FPS);


//	    printf("%i, %i, %i\n",game->grow, ch_grow, grow_decay);
        if (game->grow) {
	    int pos=ndclip((game->grow_loc+draw->xoffset)*254/W,0,254);
    	    sound->safeloopsound(0,pos,ndclip(30+game->grow*50,0,255));
//    	    printf("grow: vol=%i, pos=%i\n",game->grow,pos);
    	} else sound->safestoploopsound(0);
        if (game->hurt) {
	    int pos=ndclip((game->hurt_loc+draw->xoffset)*254/W,0,254);
    	    sound->safeloopsound(1,pos,ndclip(50+game->hurt*70,0,255));
//    	    printf("hurt: vol=%i, pos=%i\n",game->hurt,pos);
    	} else sound->safestoploopsound(1);
        if (game->sucking) {
	    int pos=ndclip((game->sucking_loc+draw->xoffset)*254/W,0,254);
    	    sound->safeloopsound(5,pos,ndclip(80+game->sucking*2,0,255));
//    	    printf("suck: vol=%i, pos=%i, suck=%i\n",game->sucking,pos,game->suck);
    	} else sound->safestoploopsound(5);
        if (!dropnext) draw->draw();
      } else {
        draw->draw_nubtest();
      }
      if (makescreenshot) {
	char sfn[80];
	snprintf(sfn,80,"screenshot_%02i.bmp",screenshotnb);
	SDL_SaveBMP(Screen,sfn);
	screenshotnb++;
	makescreenshot=false;
      }

/*
      char msg[80];
      snprintf(msg,80,"%.0f FPS",realfp100s*0.01);
      const SDL_Color fpsc = {255,255,255};
      text->drawtext_cache(msg,Screen,400,460,fpsc,text->small,A_CENTER,A_CENTER,29);
*/
 
#ifdef __EMSCRIPTEN__
      if (!dropnext) web_overlay();
#endif
      int drop = SDL_framerateDelay(&fpsm);
      if (!dropnext) SDL_Flip(Screen);
//      dropnext = false;
//      dropnext = !dropnext;
      dropnext = (dropnext || draw->detail > 9 ? false : drop); // don't drop two in a row
//      dropnext = (draw->detail > 9 ? false : drop); // don't drop two in a row
//      if (even) dropnext = true;
      // gfx detail set to 10 means never dropping a frame!
      if (drop == 2) printf("Cannot keep up! Please lower gfx detail or set higher cpu speed!\n");

      even = !even;
      frames++;
      if (dropnext) {
        dropped++;
      }
      if (frames>=FPS*10) {
        fp100s = (frames) * 100000 / (SDL_GetTicks()-ticks_fps_counter);
        realfp100s = (frames-dropped) * 100000 / (SDL_GetTicks()-ticks_fps_counter);
        printf("fps: %.2f (%.2f) /%i  (%i frames drawn, %i frames skipped in %ims)\n",0.01*fp100s,0.01*realfp100s, cfps, frames-dropped,dropped,(SDL_GetTicks()-ticks_fps_counter));
#ifndef __EMSCRIPTEN__
        // (not on the web: a tab in the background runs slowly for reasons that have nothing to do with cheating)
        if (!inmenu && fp100s < cfps*70) throw Exiter("Game is running way too slow, this is a form of cheating...",100);
#endif
        frames = 0;
        dropped = 0;
        ticks_fps_counter = SDL_GetTicks();
      }
    }
}
//static const bool kUseExceptionHandler = false;
static const bool kUseExceptionHandler = true;

#ifndef __EMSCRIPTEN__
// thanks to Stevem Craft for this snippet
void handler(int sig) {
    void *array[ 16 ];
    size_t size;
    // get void*'s for all entries on the stack
    size = backtrace(array, sizeof( array ) );
    // print out all the frames to stderr
    fprintf(stderr, "Error: signal %d:\n", sig);
    backtrace_symbols_fd( array, size, 2 );
    SDL_Quit();
    exit( 1 );
}
#endif


int main(int argc, char **argv) {

#ifdef __EMSCRIPTEN__
	const bool Fullscreen = false;  // the page takes care of that
	chdir("/app");
	web_init_filesystem();
#else
	const bool Fullscreen = true;
	if ( kUseExceptionHandler ) {
		signal(SIGSEGV, handler);
		signal(SIGBUS, handler);
	}
#endif



	printf("Initializing SDL: VIDEO...");
	if ( SDL_Init(SDL_INIT_VIDEO) < 0 )
	{
		fprintf(stderr, "Error initializing SDL: %s\n", SDL_GetError());
		return 1;
	}
	int rv = 0;
	try {
		printf("OK.\n");
		
		SDL_WM_SetCaption("NubNub", NULL);
		printf("Setting video mode: 800x480x32...");
		Uint32 flags = SDL_HWSURFACE;// | SDL_DOUBLEBUF;
		if (Fullscreen)
			flags |= SDL_FULLSCREEN;
		Screen = SDL_SetVideoMode(800, 480, 32, flags);
		if ( Screen == NULL )
			throw Exiter(SDL_GetError());
		else
			printf("OK\n");

		if (Fullscreen)				// hide mouse cursor in fullscreen
			SDL_ShowCursor(SDL_DISABLE);

		IMG_Init(IMG_INIT_PNG);
		SDL_Surface *loading=IMG_Load("gfx/wb_intro.png");
		//SDL_FillRect(Screen,NULL,SDL_MapRGB(Screen->format,0,0,0));
		SDL_BlitSurface(loading,NULL,Screen,NULL);
		SDL_Flip(Screen);
		
		printf("Splash screen OK.\n");

		SDL_Surface *icon=IMG_Load("icon.png");
		SDL_WM_SetIcon(icon, NULL);

		sound = new Sound();

		SDL_InitSubSystem(SDL_INIT_JOYSTICK);
		int numjs=SDL_NumJoysticks();
		printf("num: %i\n",numjs);
		SDL_Joystick *js;
#ifdef __EMSCRIPTEN__
		numjs = 0;  // gamepads are picked up by webui as they connect
#endif
		for(int i=0; i<numjs; i++) {
		  js = SDL_JoystickOpen(i);
		  if (js) {
		    printf("Found joystick %s\n", SDL_JoystickNameForIndex(i));
		    printf("  axes: %d\n", SDL_JoystickNumAxes(js));
		    if(!strcmp(SDL_JoystickNameForIndex(i),"nub0")) {
			nub0 = js;
			nub0idx = i;
			printf("   found left nub!\n");
		    } else if(!strcmp(SDL_JoystickNameForIndex(i),"nub1")) {
			nub1 = js;
			nub1idx = i;
			printf("   found right nub!\n");
		    } else SDL_JoystickClose(js);
		    
		  } else printf("oops\n");
		}

		game = new Game(sound);
		text = new Text();
		draw = new Draw(game,Screen,text);
//		draw->detail = 2;

		game2 = new Game(NULL);
		draw2 = new Draw(game2,Screen,text);
		draw2->menubg=true;
		menu = new Menu(Screen,text);
		load();

		// draw first frame to cache text
		draw->draw_menubg(menu->playing,true);
		menu->draw();

		SDL_Event e;
		while (SDL_PollEvent(&e)) {}
		SDL_Delay(300);
		for (int i=10; i<255; i+=10) {
		    SDL_BlitSurface(loading,NULL,Screen,NULL);
		    boxRGBA(Screen,0,0,799,479,0,0,0,i);
		    SDL_Flip(Screen);
		    if (SDL_PollEvent(&e)) {
			break;
		    } else SDL_Delay(20);
		}
		SDL_FreeSurface(loading);


		mainloop();
	}
	catch(Exiter &e)
	{
		printf("\nExiting: %s\n", e.message.c_str());
		rv = e.value;
	}
	
	save();
	//SDL_QuitSubSystem(SDL_INIT_VIDEO);
	sound->exit();
	
	SDL_Quit();
	web_game_exited();
	return rv;
}

