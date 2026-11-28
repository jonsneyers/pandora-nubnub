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
    // web port: start from zero; the bonus balls next to a wall used to get a random
    // 'properties', which the drawing code used as an index (crash, frozen game)
    int x=0,y=0;
    int dx=0,dy=0;
    int r=0;
    int ddx=0,ddy=0;
    int properties=0;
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