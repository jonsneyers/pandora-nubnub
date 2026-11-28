#ifndef DRAW_H
#define DRAW_H
#include <vector>
#include <queue>
#include <math.h>
#include <stdlib.h>

#include "SDL.h"
#include "SDL_image.h"
#include "SDL_gfx/SDL_gfxPrimitives.h"

#include "util.h"
#include "text.h"
#include "game.h"

#define SPRITES 1

class Draw {
public:
    Game *game;
    Text *text;
    SDL_Surface *screen;
    SDL_Surface *sprite[SPRITES];
    int xoffset;
    int yoffset;
    int dy;
    int clock;
    SDL_Surface *surf;
    bool menubg;
    int detail;
    int suckring;

    void draw();
    void draw_bare();
    void draw_nubtest();
    void draw_menubg(bool playing, bool scores);
    Draw(Game *g, SDL_Surface *s, Text *t) {
	game=g;
	screen=s;
	surf=SDL_DisplayFormat(screen);
	xoffset=400;
	yoffset=0;
	dy=1*P;
	text = t;
	clock = 0;
	SDL_Surface *img;
	int i=0;
	menubg=false;
	detail=10;
	img=IMG_Load("gfx/skull.png"); sprite[i++]=SDL_DisplayFormatAlpha(img); SDL_FreeSurface(img);
	suckring = 0;

    }
};

#endif