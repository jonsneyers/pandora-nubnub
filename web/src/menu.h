#ifndef MENU_H
#define MENU_H
#include <stdlib.h>

#include "SDL.h"
#include "sdl12compat.h"
#include "SDL_image.h"
#include "SDL_gfx/SDL_gfxPrimitives.h"

#include "text.h"
#include "util.h"


class Menu {
public:
    int pos;
    int dpos;
    int ppos;
    int clock;
    bool playing;
    int submenu;
    SDL_Surface *surf;
    Text *text;
    int level;
    int gfxdetail;
    int lmode;
    int rmode;

    void draw();
    void move(int d);
    Menu(SDL_Surface *s, Text *t) {
	pos = 0;
	dpos = 0;
	ppos = 0;
	submenu = 0;
	clock = 0;
	playing = false;
	surf = s;
	text = t;
	level = 1;
	gfxdetail = 10;
	lmode = rmode = 0;
    }
};


#endif