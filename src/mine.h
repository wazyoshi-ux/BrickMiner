#ifndef GOLD_MINE_H
#define GOLD_MINE_H
#include <stdint.h>
#define MINE_W 320
#define MINE_H 240
#define ANCHOR_X 160
#define ANCHOR_Y 48
#define MAX_OBJECTS 28
#define LAST_LEVEL 5
typedef enum { TITLE, PLAY, PAUSE, SHOP, LOST, WON } Phase;
typedef enum { SMALL_GOLD, LARGE_GOLD, ROCK, GEM, BAG, TNT, KIND_COUNT } Kind;
typedef enum { AIM, EXTEND, RETRACT } HookState;
typedef enum { BUY_STRENGTH, BUY_DYNAMITE, BUY_TIME } Purchase;
enum {
    EV_SHOT=1, EV_GRAB=2, EV_CASH=4, EV_BLAST=8, EV_ROUND=16,
    EV_LOST=32, EV_BUY=64, EV_DENIED=128, EV_DROP=256
};
typedef struct {
    float x,y,radius,mass;
    int value, active;
    Kind kind;
} MineObject;
typedef struct {
    Phase phase;
    HookState hook;
    MineObject objects[MAX_OBJECTS];
    int count, level, cash, earned, total, target, strength, dynamite, time_bonus;
    int cargo, events, last_value;
    uint32_t rng;
    float angle, swing_dir, rope, time_left, notice_time;
    float blast_x, blast_y, blast_time;
} Mine;
void mine_new(Mine *m, uint32_t seed);
void mine_start(Mine *m);
void mine_update(Mine *m, float dt);
void mine_fire(Mine *m);
void mine_dynamite(Mine *m);
void mine_pause(Mine *m);
int mine_price(const Mine *m, Purchase p);
int mine_buy(Mine *m, Purchase p);
void mine_next(Mine *m);
void mine_tip(const Mine *m, float *x, float *y);
int mine_take_events(Mine *m);
#endif
