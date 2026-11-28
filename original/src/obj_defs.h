#ifndef OBJ_H
#define OBJ_H

#define NB_OBJ_TYPES 5

// appearance
const int col_r[NB_OBJ_TYPES] = {255,  255,  150,  150, 200};
const int col_g[NB_OBJ_TYPES] = {255,  120,  0,    255, 255};
const int col_b[NB_OBJ_TYPES] = {150,  0,    255,  255, 200};


// creation chance (in 1/100ths of a procent per frame)
// base chance
const int create_c[NB_OBJ_TYPES] =      {1200,  150,  -80,   20,  -5};
// level multiplier
const int create_m[NB_OBJ_TYPES] =      {-10,   30,   20,    0,   1};
// clip to this range
const int create_min[NB_OBJ_TYPES] =    {300,   50,   00,    0,   0};
const int create_max[NB_OBJ_TYPES] =    {1000,  9999, 9999,  500, 15};
// then add these if special level
const int create_bonusc[NB_OBJ_TYPES] = {1500, -1000, -3000, 300, 10};
const int create_repelc[NB_OBJ_TYPES] = {400,  -10000,-400, -100, -5};
const int create_slowc[NB_OBJ_TYPES] =  {100,   100,  200,  -10,  -5};
const int create_fastc[NB_OBJ_TYPES] =  {200,   0,    -300, 50,   -5};
const int create_survic[NB_OBJ_TYPES] = {-3000, 100,  200,  -500, -10};
const int create_survim[NB_OBJ_TYPES] = {00,    20,   10,    0,   0};

// initial v and a
const int dx_max[NB_OBJ_TYPES] =   {100,  40,   40,  20,  0};
const int ddx_max[NB_OBJ_TYPES] =  {5,    1,    4,   3,   0};
const int dy_c[NB_OBJ_TYPES] =     {60,   150,  50,  100, 150};
const int dy_m[NB_OBJ_TYPES] =     {30,   25,   20,  25,  15};
const int dy_rand[NB_OBJ_TYPES] =  {150,  100,  100, 100, 100};
const int ddy_max[NB_OBJ_TYPES] =  {4,    2,    3,   5,   2};

// radius formulas
#define ER 25
#define E2R 30
#define E3R 40
#define RADIUS_FORMULA_0 ndclip(ER + rand()%ndclip(40-level,5,40) +(level%15?0:rand()%ER), 2*ER/3, 3*ER)
#define RADIUS_FORMULA_1 ndclip(E2R + rand()%(10+7*level)-5*level, 20, 5*E2R);
#define RADIUS_FORMULA_2 ndclip(E3R + rand()%(10+7*level)-5*level, 22, 5*E3R);
#define RADIUS_FORMULA_3 25
#define RADIUS_FORMULA_4 40

const bool bad_thing[NB_OBJ_TYPES] = {false, true, true, false, false};

#define ROH 480

#endif