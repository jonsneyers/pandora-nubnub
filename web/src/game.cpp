#include "game.h"

// more is tighter
#define SF_DIV 30

// more is less internal collission
#define C_DIV 20

// more is less friction
#define FRICTION 180

// more is more downwards gravity
#define GRAVITY 20

#define MUSIC_CHANGE ((level == 1 || level == 9 || level == 29 || (level > 9 && (level%10 != 2 && level%10 != 9)) || (level > 32)))
#define LAST (p.size()-1)

void Game::autostep() {
    if (abs(p[0].x/P)>200 || abs(p[0].y/P-H/2)>100) {
      p[0].dx += (p[0].y/P > H/2 ? -2000 : (p[0].y/P < H/2 ? 2000 : 0));
      p[0].dy += (p[0].x/P > 0 ? 1000 : (p[0].x < 0 ? -1000 : 0));
    }
    p[0].dx += (p[0].x)*2/P + rand()%300-150;
    p[0].dy += (p[0].y-H*P/2)*2/P + rand()%200-100;;
}

void Game::next_level() {
    if (repulsion_level()) suck=100;
    if (survival_level()) suck += 500;
    level++; score += 1000*level;
    if (sound) sound->playsound(2);
    init();
}

void Game::step() {
    if (newlevel>0) {
	newlevel--;
	if (newlevel==0 && MUSIC_CHANGE && sound) sound->playloadedmusic(0);
    }
    if (level == -1) {
	if (newlevel==0) gameover=true; //throw Exiter("Game over");
	return;
    }

    bool checksides=true;
    for (unsigned int i=0; i<p.size(); i++) pp[i]=0;
    if (o[4].size() > 0) {
      for (unsigned int i=0; i<p.size(); i++) {
	if (abs(p[i].y/P - o[4][0].y/P)<ROH) pp[i] = (p[i].x<o[4][0].x? -1 : 1);
      }
    }
    // scale input power to adjust a bit for chain length
    dx1 = dx1*(12+(int)(p.size())*2)/25;
    dy1 = dy1*(12+(int)(p.size())*2)/25;
    dx2 = dx2*(12+(int)(p.size())*2)/25;
    dy2 = dy2*(12+(int)(p.size())*2)/25;

    if (!split) splitpoint=p.size()/2-1;
    clip(splitpoint,0,p.size()-2);  // web port: was size-1, but splitpoint+1 is used below

    if (mode) {
      // left nub = end nodes, right nub = middle nodes
      p[splitpoint].x += 2*dx2/3;
      p[splitpoint].y += 2*dy2/3;
      p[splitpoint+1].x += 2*dx2/3;
      p[splitpoint+1].y += 2*dy2/3;
      if (split) {
        p[0].x += 2*dx1/3;
        p[0].y += 2*dy1/3;
        p[p.size()-1].x += 2*dx1/3;
        p[p.size()-1].y += 2*dy1/3;
      } else {
        p[0].x += dx1/3;
        p[0].y += dy1/3;
        p[p.size()-1].x += dx1/3;
        p[p.size()-1].y += dy1/3;
      }
    } else {
      // left nub = first node, right nub = last node
      p[0].x += dx1;
      p[0].y += dy1;
      p[p.size()-1].x += dx2;
      p[p.size()-1].y += dy2;
    }


    grow=0;
    hurt=0;
    sucking=0;


/*
    for (unsigned int i=0; i<p.size(); i++) {
//	for (unsigned int j=0; j<p.size(); j++) {
	for (unsigned int j=0; j<i; j++) {
	  long int s = p[i].sq_dist(p[j]);
	  if (s>50 && s < p[i].sq_contact_dist(p[j])) {
	    p[i].ddx += (p[i].x-p[j].x)/(s*C_DIV);
	    p[i].ddy += (p[i].y-p[j].y)/(s*C_DIV);
	  }
	}
    }
*/
    if (super_bonus < 20) super_bonus=0;
    else super_bonus--;

    for (unsigned int t=0; t<NB_OBJ_TYPES; t++) {
      for (unsigned int j=0; j<o[t].size(); j++) {
	o[t][j].step();
	o[t][j].properties = 0;
	if (o[t][j].out_of_sight() || o[t][j].r <= 0) {
	    o[t].erase(o[t].begin()+j);
	    j--;
	    continue;
	}
	for (unsigned int i=0; i<p.size(); i++) {
	  if (t==4) {
	    if (abs((p[i].y)/P - o[t][j].y/P) < ROH) {
	      if (abs((p[i].x)/P - o[t][j].x/P) <= o[t][j].r+2) {
	        if (p[i].x > o[t][j].x) { p[i].x = o[t][j].x+P*o[t][j].r; p[i].dx = abs(p[i].dx); }
	        if (p[i].x < o[t][j].x) { p[i].x = o[t][j].x-P*o[t][j].r; p[i].dx = -abs(p[i].dx); }
	        hurt++;
	        hurt_loc = p[i].x/P;
	        if (p[i].r>3) p[i].r--;
	        score -= 10*level;
	      }
	    }
	  } else if (!bad_thing[t]) {
	   long int s = p[i].sq_dist(o[t][j]);
	   if (s < p[i].sq_contact_dist(o[t][j])) {
	    if (t==0) {
	     if (o[t][j].r>3*ER) {
	       if (super_bonus<20) {
	        super_bonus += 12;
	        o[t][j].properties = -1;
	        break;
	       } else {
	        o[t][j].r--;
	        score += 20*level;
	        suck += 20;
	       }
	     } else {
	      o[t][j].properties = 1+i;
	      grow++; grow_loc = p[i].x/P;
	      if (p[i].r < 3*R) {
	       p[i].r += 1; score += 15; suck++;
	      } else if ((int)(p.size())<MAXNUMPOINTS) {
	       p[i].r /= 2; p.insert(p.begin()+i,p[i]);
	       if ((int)(i) <= splitpoint) splitpoint++;
	       checksides=false;
	       score += 125*level;
	       if (sound) {
	         if ((int)(p.size())==MAXNUMPOINTS) sound->playsound(6);
	         else sound->playsound(3);
	       }
	      } else {
	       score += 10;
	       for (int k=0; k<MAXNUMPOINTS+1; k++) {
		int nb=i+k; clip(nb,0,MAXNUMPOINTS-1);
		if (p[nb].r < 2*R) { p[nb].r += 1; break; }
		nb=i-k; clip(nb,0,MAXNUMPOINTS-1);
		if (p[nb].r < 2*R) { p[nb].r += 1; break; }
		if (k==MAXNUMPOINTS) {
		    next_level();
		    return;
		}
	       }
	      }
	      o[t][j].r -= 5;
	      if (o[t][j].r < 5) {
	       o[t].erase(o[t].begin()+j);
	       j--; break;
	      }
	     }
	    } else if (t==3) {
	    if (suck<-100) suck += 300;
	    suck += 200;
	    if (suck>MAX_SUCK) score += 50*level;
	    o[t][j].r = 0;
	    if (sound) sound->playsound(7);
	    }
	   } else if ((s < p[i].sq_contact_dist(o[t][j]) + 3000+abs(suck)*10) && o[t][j].r<4*ER) {
	     if (suck > 0) { sucking += (abs((p[i].x-o[t][j].x)*suck/s)+abs((p[i].y-o[t][j].y)*suck/s))/P ; sucking_loc = o[t][j].x/P; }
	     o[t][j].x += (p[i].x-o[t][j].x)*suck/s/(t==0?1:(suck>0?3:6));
	     o[t][j].y += (p[i].y-o[t][j].y)*suck/s/(t==0?1:(suck>0?3:6));
	   }
	  } else if (p[i].overlaps(o[t][j]) && newlevel==0) {
	   if (t==1) {
	    p[i].dx = (1*p[i].dx+(7+level)*o[t][j].dx)/(8+level);
	    p[i].dy = (1*p[i].dy+(7+level)*o[t][j].dy)/(8+level);
	    if (o[t][j].r<2*E2R+level) {
		o[t][j].r += 1;
		score -= 10;
		if (p[i].r>3) {
		    o[t][j].properties = 1+i;
		    if (rand()%1000 > (int)(p.size())*900/MAXNUMPOINTS) {
		      p[i].r -= 1;
		      hurt++; hurt_loc = p[i].x/P;
		    }
		} else if (p.size()>MINNUMPOINTS) {
		    if (sound) sound->playsound(4);
		    p.erase(p.begin()+i);
		    if ((int)(i) <= splitpoint) splitpoint--;
		    checksides=false;
		    score -= 150*level; break;
		} else {
//		    printf("Lost!\n");
		    level = -1; newlevel = 100;
		    if (sound) sound->stopmusic(newlevel*1000/FPS-100);
		}
	    }
	   } else if (t==2) {
	    p[i].dx = o[t][j].dx-p[i].ddx/2;
	    p[i].dy = o[t][j].dy-p[i].ddy/2;
	    if (o[t][j].r>E3R/2) {
		o[t][j].r -= 1;
		score -= 5;
		if (p[i].r>3 && rand()%1000 > (int)(p.size())*800/MAXNUMPOINTS) {
		    p[i].r -= 1;
		    hurt++;
		}
	    }
	    o[t][j].properties = 1+i;
	    if (rand()%1000 > (int)(p.size())*700/MAXNUMPOINTS) {
	      hurt++;
	      hurt_loc = p[i].x/P;
	      if (suck>MIN_SUCK) suck-=5;
	      if (suck>0) suck-=10;
	      if (suck < MIN_SUCK-5) score -= level;
	    }
	   }
	  }
	}
      }
    }



    for (unsigned int i=0; i<p.size(); i++) {
//	p[i].dx = p[i].dx*FRICTION/256 + p[i].ddx;
//	p[i].dy = p[i].dy*FRICTION/256 + p[i].ddy + GRAVITY;
	p[i].dx +=  p[i].ddx;
	p[i].dy +=  p[i].ddy;
	p[i].ddx = 0;
	p[i].ddy = GRAVITY;
	p[i].x += p[i].dx;
	p[i].y += p[i].dy;
	p[i].dx = p[i].dx*FRICTION/256;
	p[i].dy = p[i].dy*FRICTION/256;
	
	// slight but increasing inwards gravity
//	p[i].ddx += (- p[i].x/P)*(4+level)/400;
//	p[i].ddy += (H/2 - p[i].y/P)*(4+level)/400;
	
	clip(p[i].x,-W*P,W*P);
	clip(p[i].y,0,H*P);
//	printf("p[%i] = (%i,%i)\n",i,p[i].x/P,p[i].y/P);
    }


    for (unsigned int i=0; i<p.size()-1; i++) {
	  if (split && (int)(i) == splitpoint) continue;
//	  if (o[4].size() > 0 && pp[i]*pp[i+1] < 0) continue;
	  long int s = p[i].sq_dist(p[i+1]);
	  int f = (s<(p[i].sq_contact_dist(p[i+1]) + 10) ? -1 : 10);
	  p[i].ddx   -= f*(p[i].x-p[i+1].x)*SF_DIV/1000;//00*ndclip(100*p[i+1].r/p[i].r,70,130);
	  p[i].ddy   -= f*(p[i].y-p[i+1].y)*SF_DIV/1000;//00*ndclip(100*p[i+1].r/p[i].r,70,130);
	  p[i+1].ddx += f*(p[i].x-p[i+1].x)*SF_DIV/1000;//00*ndclip(100*p[i].r/p[i+1].r,70,130);
	  p[i+1].ddy += f*(p[i].y-p[i+1].y)*SF_DIV/1000;//00*ndclip(100*p[i].r/p[i+1].r,70,130);
    }

    for (int t=0; t<NB_OBJ_TYPES; t++) {
      if (rand()%10000 < ndclip(create_c[t]+level*create_m[t],create_min[t],create_max[t])
			+(bonus_level()?create_bonusc[t]:0)
			+(slow_level()?create_slowc[t]:0)
			+(fast_level()?create_fastc[t]:0)
			+(repulsion_level()?create_repelc[t]:0)
			+(survival_level()?create_survic[t]+level*create_survim[t]:0)
			) {
	if (t==4 && o[t].size()>0) continue;
	Point ne;
	ne.properties = 0;
	if (t==0) ne.r = RADIUS_FORMULA_0;
	if (t==1) ne.r = RADIUS_FORMULA_1;
	if (t==2) ne.r = RADIUS_FORMULA_2;
	if (t==3) ne.r = RADIUS_FORMULA_3;
	if (t==4) ne.r = RADIUS_FORMULA_4;
	if (t==4) ne.x = rand()%(W*P)-W*P/2;
	else ne.x = rand()%(2*W*P)-W*P;
	ne.y = -ne.r*P;
	ne.dy = dy_c[t]+rand()%(dy_rand[t]+1)+level*dy_m[t];
	ne.dx = rand()%(dx_max[t]*2+1) - dx_max[t] + (t!=4?ne.x*ne.dy/W/P:0);
	ne.ddx = rand()%(ddx_max[t]*2+1) - ddx_max[t];
	ne.ddy = rand()%(ddy_max[t]+1);
	if (t==4) { ne.y -= ROH*P;
	    Point b;
	    b.x = ne.x - 300*P;
	    b.y = ne.y;
	    b.dy = ne.dy;
	    b.dx = ne.dx;
	    b.ddy = ne.ddy;
	    b.ddx = ne.ddx;
	    b.r = ER*4;
	    o[0].push_back(b);
	    b.x = ne.x + 300*P;
	    o[0].push_back(b);
	}
	o[t].push_back(ne);
      }
    }

    if (o[4].size() > 0 && checksides) {
      for (unsigned int i=0; i<p.size(); i++) {
	if (pp[i] == 1) clip(p[i].x, o[4][0].x+P*o[4][0].r, 2*W*P);
	if (pp[i] == -1) clip(p[i].x, -2*W*P, o[4][0].x-P*o[4][0].r);
      }
    }


//    printf("%u balls (e: %u, e2: %u)\n",p.size(),e.size(),e2.size());
    clock++;
    if (suck>0 && rand()%1000 < 1+suck/15+level) {
      suck--;
    }
    if (suck<0 && rand()%1000 < 20-suck/2-level) {
      suck++;
    }
//    if (suck>3000) suck--;
   clip(suck,MIN_SUCK,MAX_SUCK);

    if (repulsion_level() && suck > MIN_SUCK*(int)(p.size())/MAXNUMPOINTS) suck=MIN_SUCK*(int)(p.size())/MAXNUMPOINTS;
    if (survival_level()) {
	survival_time--;
	if (survival_time <= 0) {
	    next_level();
	    if ((int) p.size() == MAXNUMPOINTS) score += 100*level;
	}
	if (survival_time <= 10*FPS && (survival_time%FPS) == 0) {
	    if (sound) sound->playsound(8);
	}
    }

   if (level>5 && (clock%4 == 0)) score += (repulsion_level()?-level/3:level/5);
   if (score > top_score) {
	top_score = score;
	new_record = true;
   }
}

void Game::init() {
    gameover=false;
    clock=0;
    dx1 = dx2 = dy1 = dy2 = 0;
    MAXNUMPOINTS=ndclip(10+level/5 + (bonus_level()?10:0),10,25);
    int x1 = -100*P;
    int x2 = 100*P;
    int y1 = 300*P;
    int y2 = 300*P;
    if (p.size()>0) {
	x1 = p[0].x;
	y1 = p[0].y;
	x2 = p[p.size()-1].x;
	y2 = p[p.size()-1].y;
    }
    p.clear();
    int NP=(survival_level()?MAXNUMPOINTS:NUMPOINTS);
    for (int i=0; i<NP; i++) {
	Point np;
	p.push_back(np);
	p[i].x = (i*x2+ (NP-1-i)*x1)/(NP-1);
	p[i].y = (i*y2+ (NP-1-i)*y1)/(NP-1);
	p[i].dx=p[i].dy=0;
	p[i].ddx=p[i].ddy=0;
	p[i].r = (survival_level()?2*R:R);
    }
    splitpoint = NP/2-1;
    for (int i=0; i<NB_OBJ_TYPES; i++) o[i].clear();
    hurt = grow = sucking = 0;
    hurt_loc = grow_loc = sucking_loc = 400;
    newlevel=100;
    survival_time=FPS*50;

    if (MUSIC_CHANGE && sound) {
	if (level>1) sound->stopmusic(1000);
	if (bonus_level()) sound->loadmusic(BONUSMUSIC);
	else if (survival_level()) sound->loadmusic(SURVMUSIC);
	else if (repulsion_level()) sound->loadmusic(REPULMUSIC);
	else if (slow_level()) sound->loadmusic(SLOWMUSIC);
	else if (fast_level()) sound->loadmusic(FASTMUSIC);
	else {
	 if (level == 1) sound->loadmusic(LEVEL1MUSIC);
	 if (level == 11) sound->loadmusic(LEVEL11MUSIC);
	 if (level == 18) sound->loadmusic(LEVEL16MUSIC);
	 if (level == 21) sound->loadmusic(LEVEL21MUSIC);
	 if (level == 28) sound->loadmusic(LEVEL26MUSIC);
	 if (level == 29) sound->loadmusic(LEVEL29MUSIC);
	 if (level == 31) sound->loadmusic(LEVEL31MUSIC);
	 if (level > 32) {
	    if (level%10 == 8) sound->loadmusic(LEVEL1MUSIC);
	    else if (level%10 == 9) sound->loadmusic(LEVEL11MUSIC);
	    else if (level%10 == 1) sound->loadmusic(LEVEL16MUSIC);
	    else if (level%10 == 2) sound->loadmusic(LEVEL21MUSIC);
	 }
	}
    }
    super_bonus = 0;
    if (level>max_level) max_level=level;
}

void Game::begin() {
    level = 1;
    mode = false;
    split = false;
    score = 0;
    suck = 0;
    new_record = false;
    p.clear();
    init();
}
Game::Game(Sound *s) {
    sound = s;
    top_score = 0;
    max_level = 1;
    begin();
    for (int i=0; i<VERYMAXNUMPOINTS; i++)
	pp[i] = 0;
}
