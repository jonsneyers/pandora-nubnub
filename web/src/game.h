#ifndef GAME_H
#define GAME_H
#include <vector>
#include <queue>
#include <math.h>
#include <stdlib.h>


#include "util.h"
#include "geom.h"
#include "obj_defs.h"
#include "sound.h"


#define NUMPOINTS 4
#define VERYMAXNUMPOINTS 100
#define MINNUMPOINTS 2
#define R 10

#define MIN_SUCK (-1000)
#define MAX_SUCK 2000

class Game {
public:
    int dx1,dx2,dy1,dy2;
    bool mode;
    bool split;
    int splitpoint;
    bool gameover;
    int score;
    int top_score;
    int max_level;
    bool new_record;
    int level;
    int MAXNUMPOINTS;
    int suck;

    int hurt; // 0 : not hurt; other value: hurt amount
    int grow; // 0 : not growing; other value: growth amount
    int sucking;
    int hurt_loc;
    int grow_loc;
    int sucking_loc;

    int clock;
    int survival_time;

    int super_bonus;
    int pp[VERYMAXNUMPOINTS];



    int newlevel;
//    Point p[NUMPOINTS+1];
    std::vector<Point> p;
    std::vector<Point> o[NB_OBJ_TYPES];
    Sound *sound;
    void step();
    void autostep();
    void init();
    void begin();
    void next_level();
    Game(Sound *s);
    inline bool bonus_level() { return (level == 10) || (level >= 10 && level%5 == 0); }
    inline bool slow_level() { return level > 10 && level%10 == 3; }
    inline bool survival_level() { return (level==9) || (level > 10 && level%10 == 4); }
    inline bool fast_level() { return level > 10 && level%10 == 6; }
    inline bool repulsion_level() { return level > 10 && level%10 == 7; }
};

#endif