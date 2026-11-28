#include "draw.h"
#include "geom.h"
const SDL_Color white = {255,255,255};
const SDL_Color timer = {255,100,0};
const SDL_Color timer2 = {255,255,0};

#define NTBSIZE 8

void Draw::draw_nubtest() {
//    printf("%i,%i\n",W/4+game->dx1/100,H/2+game->dy1/100);
    boxRGBA(surf,200+game->dx1/50-NTBSIZE/2,H/2+game->dy1/50-NTBSIZE/2-20,
                 200+game->dx1/50+NTBSIZE/2,H/2+game->dy1/50+NTBSIZE/2-20,255,255,0,150);
    boxRGBA(surf,600+game->dx2/50-NTBSIZE/2,H/2+game->dy2/50-NTBSIZE/2-20,
                 600+game->dx2/50+NTBSIZE/2,H/2+game->dy2/50+NTBSIZE/2-20,255,255,0,150);
    SDL_BlitSurface(surf,NULL,screen,NULL);
    boxRGBA(screen,200+game->dx1/50-NTBSIZE,H/2+game->dy1/50-NTBSIZE-20,
                 200+game->dx1/50+NTBSIZE,H/2+game->dy1/50+NTBSIZE-20,255,155,155,150);
    boxRGBA(screen,600+game->dx2/50-NTBSIZE,H/2+game->dy2/50-NTBSIZE-20,
                 600+game->dx2/50+NTBSIZE,H/2+game->dy2/50+NTBSIZE-20,255,155,155,150);
    text->drawtext_c("Game Paused",screen,400,390,white,text->title);
    
}

void Draw::draw_menubg(bool playing, bool scores) {
//    yoffset=0;
    if (playing) {
	menubg=true;
	draw();
	menubg=false;
    } else if (scores) {
	char msg[100];
	snprintf(msg,100,"Highest level: %i",game->max_level);
	text->drawtext_cache(msg,screen,790,447,white,text->small,A_RIGHT,A_BOTTOM, 6);
	snprintf(msg,100,"Top score: %i",game->top_score);
	text->drawtext_cache(msg,screen,790,470,white,text->small,A_RIGHT,A_BOTTOM, 7);
    }
//    else clock++;

//    int foo=abs(250-(clock%500));
//    boxRGBA(screen,0,0,W,H, 0,0,0, 80+foo/2);
/*
    const int N=2;
    for (int i=0; i<H; i += N)
      boxRGBA(screen,0,i,W,i+N-1, i*100/H,
    				  i*foo/H,
    				  250-i*foo/H,
    				  255-playing*80);*/
}

void Draw::draw_bare() {
//    SDL_FillRect(screen,NULL,SDL_MapRGB(screen->format,50,150,100));
    const int N=2;
    int vgriddist=(70-10*(game->level%4))*P;
    if (game->newlevel) vgriddist = (game->newlevel*(70-10*((game->level+3)%4))*P + (100-game->newlevel)*vgriddist)/100;
    int hgriddist=(50-7*(game->level%4))*P;
    if (game->newlevel) hgriddist = (game->newlevel*(50-7*((game->level+3)%4))*P + (100-game->newlevel)*hgriddist)/100;

    SDL_Rect re;

    clock++;


    if (menubg) {
     for (int i=0; i<H; i += N)
      boxRGBA(screen,0,i,W,i+N-1, i*100/H,
    				  i*40/H,
    				  40-i*35/H,
    				  255);
    } else if (game->newlevel==0 || game->level==1) {
     for (int i=0; i<H; i += N)
      boxRGBA(screen,0,i,W,i+N-1, (!game->bonus_level()?((game->level+2) % 3)*i*80/H: ndclip(abs(yoffset-hgriddist/2)*400/hgriddist,0,150)*i/H),
    				  (game->level%5)*40-(game->level%5)*i*35/H + (game->bonus_level()?abs(xoffset-W/2)*300/W:0),
    				  ((game->level)%2)*(20+i*100/H),
    				  255);

    } else if (game->newlevel>0) {
      for (int i=0; i<H; i += N) {
        int r0 = (!game->bonus_level()?((game->level+2) % 3)*i*80/H: ndclip(abs(yoffset-hgriddist/2)*400/hgriddist,0,150)*i/H);
        int b0 = ((game->level+4)%2)*(20+i*100/H);
        int g0 = ((game->level+5)%5)*40-((game->level+5)%5)*i*35/H + (game->bonus_level()?abs(xoffset-W/2)*300/W:0);
        int r1 = ((game->level+4) % 3)*(i*80/H);
        int b1 = ((game->level+3)%2)*(20+i*100/H);
        int g1 = ((game->level+4)%5)*40-((game->level+4)%5)*i*35/H;
        boxRGBA(screen,0,i,W,i+N-1, (r1*game->newlevel + r0*(100-game->newlevel))/100,
    				    (g1*game->newlevel + g0*(100-game->newlevel))/100,
    				    (b1*game->newlevel + b0*(100-game->newlevel))/100,
    				    255);
      }
    }


    int txoffset = 0;
    for (unsigned int i=0; i<game->p.size(); i++) {
//        printf("Txoffset=%i,  x=%i\n",txoffset,game->p[i].x/P);
	txoffset += game->p[i].x/P;
    }
    txoffset = txoffset/((int) (game->p.size()));
    if (game->o[4].size() > 0 && game->super_bonus > 0) txoffset = game->o[4][0].x/P;
    clip(txoffset,-W/2-30,W/2+30);
    txoffset = W/2 -txoffset;

    bool ghosting = ((txoffset-xoffset)/15 != 0);
    xoffset += (txoffset-xoffset)/15;

//    filledCircleRGBA(screen,x1,y1,20,255,0,0,200);
//    filledCircleRGBA(screen,x2,y2,20,0,255,0,200);
//    thickLineRGBA(screen,x1,y1,x2,y2,10,255,0,255,100);

//ghosting=false;
    if (detail>3) {
      for (int x=vgriddist; x<=2*W*P; x+=vgriddist)
	lineRGBA(screen,x/2/P+xoffset,0,
	                x*2/P+xoffset,H,
	                200,255,255,ndclip((120+80*ghosting)/(menubg?2:1),0,200));
      for (int x=0; x>=-2*W*P; x-=vgriddist)
	lineRGBA(screen,x/2/P+xoffset,0,
	                x*2/P+xoffset,H,
	                200,255,255,ndclip((120+80*ghosting)/(menubg?2:1),0,200));
    }
    if (detail>2)
      for (int y=0; y<=H*P; y+= hgriddist+(y+yoffset)/12)
	lineRGBA(screen,0,(y+yoffset)/P,
	                W,(y+yoffset)/P,
	                200,255,255,ndclip(200-100*menubg,0,200));

    dy = P+game->level*P/20;
    yoffset += dy;
    if (yoffset >= hgriddist) yoffset -= hgriddist;

    int maxsr = (game->suck<0 ? 42 : 50);
    if (detail>8) {
     //ndclip(50 - abs(game->suck/100), 30, 50);
     for (int i=0; i<(int)game->p.size(); i++) {
//      if ((clock%2) == (i%2)) continue; // alternate drawing or not drawing between frames
      for (int k=0; ; k++) {
        bool last = ((k+1)*maxsr > sqrt(3000+abs(game->suck)*10));
	circleRGBA(screen,game->p[i].x/P+xoffset,game->p[i].y/P,
		    game->p[i].r+suckring+k*maxsr,
		    (game->suck<0?155:155),
		    (game->suck<0?50:255),
		    (game->suck<0?255:50),
		    170-maxsr
		    -(170-maxsr)*last*ndclip(suckring,0,maxsr)/maxsr);
	if (last) break;
      }
     }
    }
     //int srd = -game->suck/300;
     //if (srd == 0) 
    int srd = (game->suck<0 ? 2 : -2);
    suckring += srd;
    if (suckring >= maxsr) suckring -= maxsr;
    if (suckring <= 0) suckring += maxsr;

    if (detail>7) {
     for (int t=0; t<NB_OBJ_TYPES; t++) {
      for (unsigned int i=0; i<game->o[t].size(); i++) {
        if (t!=4) {
          filledEllipseRGBA(screen,game->o[t][i].x/P+xoffset,4*game->o[t][i].y/P/3+20,
		    game->o[t][i].r + (t==3 ? abs(10-(clock%21)):0),
		    (game->o[t][i].r + (t==3 ? abs(10-(clock%21)):0))/2,
		    col_r[t]/4,
		    (col_g[t]*(t==0 && game->o[t][i].r>3*ER?abs(20-(clock%41)):20)/20)/5,
		    (col_b[t]*(t!=3?20:abs(20-(clock%41)))/20)/3,
//		    0,0,0,
		    70);
	}
      }
     }
    }


    
    if (game->newlevel==0 || clock%10<6 || menubg) {
    if (detail>6)
     for (unsigned int i=0; i<game->p.size(); i++) {
	filledCircleRGBA(screen,game->p[i].x/P/4*4+xoffset,game->p[i].y/P/4*4,
		    game->p[i].r/3+game->p[i].r*2*ndclip(suckring,0,maxsr)/maxsr,
//		    255,
//		    210,
//		    200,
		    (game->suck<0?155:155),
		    (game->suck<0?50:255),
		    (game->suck<0?255:50),
//		    ndclip(100+400-300*i/(game->p.size()-1),100,255),
//		    ndclip(100+500*i/(game->p.size()-1),100,255),
//		    120+abs(100-200*i/(game->p.size()-1)),
		    abs(game->suck/20)+100*ndclip(maxsr-suckring,0,maxsr)/maxsr);
     }
    if (detail>1)
     for (unsigned int i=1; i<game->p.size(); i++) {
	if (game->split && (int)(i)-1 == game->splitpoint) continue;
	thickLineRGBA(screen,game->p[i-1].x/P+xoffset,game->p[i-1].y/P,
			     game->p[i].x/P+xoffset,game->p[i].y/P,4,
			     255*(game->pp[i]*game->pp[i-1] < 0?0:1),
			     255,
			     255,
			     200);
     }
    for (unsigned int i=0; i<game->p.size(); i++) {
	filledCircleRGBA(screen,game->p[i].x/P+xoffset,game->p[i].y/P,
		    game->p[i].r,
		    ndclip(400-300*i/(game->p.size()-1),0,255),
		    ndclip(500*i/(game->p.size()-1),0,255),
		    70+abs((int)(100-200*i/(game->p.size()-1))),
//		    255-250*i/(game->p.size()-1),
//		    235*i/(game->p.size()-1),
//		    200-abs(200-400*i/(game->p.size()-1)),
		    200);
    }
    }

/*
	    re.x = 0;
	    re.y = 0;
	    re.w = 800;
	    re.h = 479;
	    SDL_SetClipRect(screen,&re); // don't blit on last line to avoid bug in NEON blitter
*/

    for (int t=0; t<NB_OBJ_TYPES; t++) {
      for (unsigned int i=0; i<game->o[t].size(); i++) {
        if (t==4) {
          boxRGBA(screen,game->o[t][i].x/P+xoffset-game->o[t][i].r,
                         game->o[t][i].y/P-ROH,
                         game->o[t][i].x/P+xoffset+game->o[t][i].r,
                         game->o[t][i].y/P+ROH,
			col_r[t],col_g[t]*abs(20-(clock%41))/20,col_b[t], 255);
	  if (detail>0)
	  for (int k=-ROH+24; k<=ROH-32-24; k += 48) {
	    re.x = game->o[t][i].x/P+xoffset - 16;
	    re.y = game->o[t][i].y/P +k;
	    SDL_BlitSurface(sprite[0],NULL,screen,&re);
	  }
        } else {
          bool sb = (t==0 && game->o[t][i].r>3*ER);
          filledCircleRGBA(screen,game->o[t][i].x/P+xoffset,game->o[t][i].y/P,
		    game->o[t][i].r + (t==3 ? abs(10-(clock%21)):0),
		    (sb && game->super_bonus?255:col_r[t]),
		    (sb && game->super_bonus?255:col_g[t]*(sb?abs(20-(clock%41)):20)/20),
		    (sb && game->super_bonus?255:col_b[t]*(t!=3?20:abs(20-(clock%41)))/20),
		    200 - 100*(t==1 && game->o[t][i].r >= 2*E2R+game->level) - 100*menubg);
	}
	if (bad_thing[t] && detail>4 && game->o[t][i].properties > 0
	    && game->o[t][i].properties <= (int)game->p.size()) {
	    thickLineRGBA(screen, game->o[t][i].x/P+xoffset,game->o[t][i].y/P,
	    game->p[game->o[t][i].properties -1].x/P+xoffset + rand()%31-15,
	    game->p[game->o[t][i].properties -1].y/P + rand()%31-15,
	    4,
	    col_r[t],col_g[t],col_b[t], 255);
	}
	if (!bad_thing[t] && detail>5 && game->o[t][i].properties > 0
	    && game->o[t][i].properties <= (int)game->p.size()) {
	    filledCircleRGBA(screen,
	    ((30-(clock%31))*game->o[t][i].x/P + ((clock%31))*game->p[game->o[t][i].properties -1].x/P)/30
	    +xoffset,
	    ((30-(clock%31))*game->o[t][i].y/P + ((clock%31))*game->p[game->o[t][i].properties -1].y/P)/30,
	    10,
	    col_r[t],col_g[t],col_b[t], 200);
	}
	if (bad_thing[t] && detail>0) {
	    re.x = game->o[t][i].x/P+xoffset - 16;
	    re.y = game->o[t][i].y/P - 16;
	    SDL_BlitSurface(sprite[0],NULL,screen,&re);
	}
      }
    }
/*
	    re.x = 0;
	    re.y = 0;
	    re.w = 800;
	    re.h = 480;
	    SDL_SetClipRect(screen,&re);
*/
}

void Draw::draw() {
    draw_bare();

    char msg[100];
    if (game->newlevel && !menubg) {
	if (game->bonus_level())
	    snprintf(msg,100,"Bonus Round!");
	else if (game->repulsion_level())
	    snprintf(msg,100,"Repulsion Round!");
	else if (game->survival_level())
	    snprintf(msg,100,"Survive!");
	else if (game->slow_level())
	    snprintf(msg,100,"Slow-mo Round!");
	else if (game->fast_level())
	    snprintf(msg,100,"Hyper Round!");
	else if (game->level == 1)
	    snprintf(msg,100,"Go!");
	else if (game->level > 1)
	    snprintf(msg,100,"Level %i",game->level);
	else
	    snprintf(msg,100,"Game Over!");
      text->drawtext_cache(msg,screen,W/2,H/2 + ndclip((50-game->newlevel)*(50-game->newlevel)*(50-game->newlevel)*H/125000,-H/2-50,H/2+50),white,text->title,A_CENTER,A_CENTER, 0);
    }

    int tr = 0;
    for (unsigned int i=0; i<game->p.size(); i++) {
        if (game->p[i].r < 2*R) tr += game->p[i].r-3;
        else tr += 2*R-3;
    }
    tr = tr*1000/(game->MAXNUMPOINTS*(2*R-3));
/*
    if ((int)(game->p.size()) < game->MAXNUMPOINTS)
      snprintf(msg,100,"%i/%i (%i%%)",game->p.size(),game->MAXNUMPOINTS,tr/10);
    else {
      snprintf(msg,100,"Eat! (%.1f%%)",0.1*tr);
    }
    text->drawtext_r(msg,screen,780,450,white,text->small);
*/
    if (game->level > 0)
	snprintf(msg,100,"Level %i",game->level);
    else
	snprintf(msg,100,"GAME OVER!");
    text->drawtext_cache(msg,screen,20,10,white,text->small,A_LEFT,A_TOP, 1);
    boxRGBA(screen,19,34,20+201,46,0,0,0,100);
    boxRGBA(screen,20,35,20+tr*200/1000,45,255,255,50,150);
    snprintf(msg,100,"%i/%i (%i%%)",game->p.size(),game->MAXNUMPOINTS,tr/10);
    text->drawtext_cache(msg,screen,20,50,white,text->small,A_LEFT,A_TOP, 2);

    boxRGBA(screen,19,434,20+201,446,0,0,0,100);
    if (game->suck >= 0) {
      boxRGBA(screen,20,435,20+game->suck*200/MAX_SUCK,445,155,255,50,150);
      snprintf(msg,100,"Attraction: %i",game->suck*1000/MAX_SUCK);
      text->drawtext_cache(msg,screen,20,450,white,text->small,A_LEFT,A_TOP, 3);
    } else {
      boxRGBA(screen,220-game->suck*200/MIN_SUCK,435,220,445,155,50,255,150);
      snprintf(msg,100,"Attraction: %i (repulsion)",-game->suck*1000/MIN_SUCK);
//      text->drawtext_cache(msg,screen,220,450,white,text->small,A_RIGHT,A_TOP, 3);
      text->drawtext_cache(msg,screen,20,450,white,text->small,A_LEFT,A_TOP, 3);
    }

    snprintf(msg,100,"%i",game->score);
    text->drawtext_cache(msg,screen,780,10,white,text->big,A_RIGHT,A_TOP, 4);
    
    if (game->survival_level()) {
	    snprintf(msg,100,"%.1f",game->survival_time*(1.0/FPS));
	    text->drawtext_cache(msg,screen,400,10,(game->survival_time%(FPS) > FPS/5 || game->survival_time > FPS*11 ? timer:timer2),text->title,A_CENTER,A_TOP, 6);
    }

    if (game->new_record) {
      if (clock%50 < 30) {
        if (game->score == game->top_score) {
	  text->drawtext_cache("Top score!",screen,780,470,white,text->big,A_RIGHT,A_BOTTOM, 5);
	} else {
	  text->drawtext_cache("New top score reached!",screen,780,470,white,text->normal,A_RIGHT,A_BOTTOM, 5);
	}
      }
    }
}
