#ifndef GEOM_H
#define GEOM_H
#include <vector>
#include <queue>
#include <math.h>
#include <stdlib.h>


#include "util.h"

#define W 800
#define H 480
#define P 128


class Point {
public:
    int x,y;
    int dx,dy;
    int r;
    int ddx,ddy;
    int properties;
    inline long int sq_dist(Point &p) {
       return (x-p.x)/P*(x-p.x)/P + (y-p.y)/P*(y-p.y)/P;
    }
    inline long int sq_contact_dist(Point &p) {
       return (r+p.r)*(r+p.r);
    }
    inline bool overlaps(Point &p) {
       return sq_dist(p) <= sq_contact_dist(p);
    }
    inline void step() {
	x += dx;
	y += dy;
	dx += ddx;
	dy += ddy;
    }
    inline bool out_of_sight() {
       bool o=false;
       if (y/P > H+r+500) o = true;
       if (x/P > W+r && dx>0) o = true;
       if (x/P < -W-r && dx<0) o = true;
       return o;
    }


};


#endif