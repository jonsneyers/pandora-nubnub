#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <argp.h>
#include <signal.h>
#include <execinfo.h>

#include "SDL.h"
#include "SDL_image.h"
#include "SDL_gfx/SDL_framerate.h"
#include "util.h"
#include "game.h"
#include "draw.h"
#include "text.h"
#include "menu.h"
#include "sound.h"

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

void save() {
	FILE *fp = fopen("hiscore", "w+");
	if (fp) {
	    fprintf(fp, "%d\n", game->top_score);
	    fclose(fp);
	}
	else {
		printf("Unable to write highscore file!\n");
	}
	fp = fopen("settings", "w+");
	if (fp) {
	    fprintf(fp, "102   // NubNub version\n");
	    fprintf(fp, "%d  // Max level reached\n", game->max_level);
	    fprintf(fp, "%d  // Graphics detail (0 = lowest, 10 = highest)\n", draw->detail);
	    fprintf(fp, "%d  // Left shoulder button mode\n", menu->lmode);
	    fprintf(fp, "%d  // Right shoulder button mode\n", menu->rmode);
	    fclose(fp);
	}
	else {
		printf("Unable to write settings file!\n");
	}
}
void load() {
	FILE *fp = fopen("hiscore", "r");
	char buff[100];
	if (fp) {
	    fgets(buff, 100, fp);
	    game->top_score = strtol(buff,NULL,10);
	    fclose(fp);
	}
	fp = fopen("settings", "r");
	if (fp) {
	    fgets(buff, 100, fp);
	    int sv = strtol(buff,NULL,10);
	    if (sv > 102 || sv < 101) throw Exiter("Invalid settings version");
	    fgets(buff, 100, fp);
	    game->max_level = strtol(buff,NULL,10);
	    if (sv > 101) {
	      fgets(buff, 100, fp);
	      draw->detail = strtol(buff,NULL,10);
	      fgets(buff, 100, fp);
	      menu->lmode = strtol(buff,NULL,10);
	      fgets(buff, 100, fp);
	      menu->rmode = strtol(buff,NULL,10);
	    } else {
	      draw->detail = 8;
	      menu->lmode = 0;
	      menu->rmode = 0;
	    }
	    fclose(fp);
	} else {
	    game->max_level = 1;
	    draw->detail = 8;
	    menu->lmode = 0;
	    menu->rmode = 0;
	}
	menu->gfxdetail = draw2->detail = draw->detail;
	
}


#define SCALE 4
void do_nub(int index) {
   Game *g = (inmenu?game2:game);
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
    inmenu=true;
    if (paused) { sound->unmute(); paused=false; }
    sound->mute_sound();
}
void menu_action() {
      if (menu->submenu != 0) {
        if (menu->submenu == 3 && menu->pos != 3) return;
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
void do_key(int k, int down) {
    if (down) {
      if (k == SDLK_s ) makescreenshot=true;
      if (menu->lmode < 2 && (k == SDLK_1 || k == SDLK_q)) menu->lmode = (menu->lmode+1)%2;
      if (menu->lmode==2 && k == SDLK_RSHIFT) { invert_L1 = !invert_L1; }
      if (menu->rmode < 2 && (k == SDLK_BACKSPACE || k == SDLK_p)) menu->rmode = (menu->rmode+1)%2;
      if (menu->rmode==2 && k == SDLK_RCTRL) { invert_R1 = !invert_R1; }
    }

    keydown[k]=down;
    if (inmenu) {
      if (!down) return;
      switch (k) {
        case SDLK_UP: menu->move(-1); break;
        case SDLK_DOWN: menu->move(1); break;
        case SDLK_LEFT:
        case SDLK_RIGHT:
        case SDLK_RSHIFT:
        case SDLK_RCTRL:
		if (menu->pos==0 && !menu->playing && menu->submenu==0) {
		    if (k == SDLK_LEFT) menu->level--;
		    if (k == SDLK_RIGHT) menu->level++;
		    if (menu->level < 1) menu->level = game->max_level;
		    if (menu->level > game->max_level) menu->level = 1;
		    if (k == SDLK_RSHIFT) menu->level -= 10;
		    if (k == SDLK_RCTRL) menu->level += 10;
		    clip(menu->level,1,game->max_level);
		} else if (menu->submenu==3) {
		    int delta = 0;
		    if (k == SDLK_LEFT) delta = -1;
		    if (k == SDLK_RIGHT) delta = 1;
		    switch (menu->pos) {
			case 0: menu->lmode += delta; clip(menu->lmode,0,2); break;
			case 1: menu->rmode += delta; clip(menu->rmode,0,2); break;
			case 2: menu->gfxdetail += delta; clip(menu->gfxdetail,0,10);
			        draw->detail = draw2->detail = menu->gfxdetail; break;
			default: break;
		    }
		}
		break;
        case SDLK_RETURN:
        case SDLK_END:
        case SDLK_HOME:
        case SDLK_PAGEDOWN:
        case SDLK_PAGEUP:
		menu_action();
		break;
	case SDLK_SPACE:
	case SDLK_LCTRL:
		if (menu->submenu) menu->submenu=0;
		else if (menu->playing) { inmenu=false; sound->unmute(); }
		break;
	case SDLK_ESCAPE: throw Exiter("Pressed ESC");
        default: break;
      }
    } else {
//      if (k == SDLK_z && down) { game->level--; game->init(); }
//      if (k == SDLK_x && down) { game->level++; game->init(); }
      if (k == SDLK_LALT && down) { paused = !paused; if (paused) {sound->mute();} else {sound->unmute();} }
      if ((k == SDLK_ESCAPE || k == SDLK_SPACE ||
          k == SDLK_LCTRL) && down) go_to_menu();
    }
}
#define KEYSCALE 6000
void do_held_keys() {
    if (inmenu) {
      game2->mode =  (menu->lmode == 2 ? invert_L1 : menu->lmode ^ keydown[SDLK_RSHIFT]);
      game2->split =  (menu->rmode == 2 ? invert_R1 : menu->rmode ^ keydown[SDLK_RCTRL]);
    } else {
      game->mode =  (menu->lmode == 2 ? invert_L1 : menu->lmode ^ keydown[SDLK_RSHIFT]);
      game->split =  (menu->rmode == 2 ? invert_R1 : menu->rmode ^ keydown[SDLK_RCTRL]);
    }
    do_nub(0);
    do_nub(1);
    if (inmenu) return;

    for (int k=0; k<500; k++) {
	if (keydown[k]) {
	    switch (k) {
		case SDLK_UP: game->dy1=-KEYSCALE; break;
		case SDLK_DOWN: game->dy1=KEYSCALE; break;
		case SDLK_LEFT: game->dx1=-KEYSCALE; break;
		case SDLK_RIGHT: game->dx1=KEYSCALE; break;
		case SDLK_PAGEUP: game->dy2=-KEYSCALE; break;
		case SDLK_PAGEDOWN: game->dy2=KEYSCALE; break;
		case SDLK_HOME: game->dx2=-KEYSCALE; break;
		case SDLK_END: game->dx2=KEYSCALE; break;
		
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
        if (!inmenu && fp100s < cfps*70) throw Exiter("Game is running way too slow, this is a form of cheating...",100);
        frames = 0;
        dropped = 0;
        ticks_fps_counter = SDL_GetTicks();
      }
    }
}
//static const bool kUseExceptionHandler = false;
static const bool kUseExceptionHandler = true;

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


int main(int argc, char **argv) {

	const bool Fullscreen = true;
	if ( kUseExceptionHandler ) {
		signal(SIGSEGV, handler);
		signal(SIGBUS, handler);
	}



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
		for(int i=0; i<numjs; i++) {
		  js = SDL_JoystickOpen(i);
		  if (js) {
		    printf("Found joystick %s\n", SDL_JoystickName(i));
		    printf("  axes: %d\n", SDL_JoystickNumAxes(js));
		    if(!strcmp(SDL_JoystickName(i),"nub0")) {
			nub0 = js;
			nub0idx = i;
			printf("   found left nub!\n");
		    } else if(!strcmp(SDL_JoystickName(i),"nub1")) {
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
	return rv;
}

