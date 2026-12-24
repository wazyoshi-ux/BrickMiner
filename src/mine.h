#ifndef GOLD_MINE_H
#define GOLD_MINE_H
#include <stdint.h>
#define MINE_W 320
#define MINE_H 240
#define ANCHOR_X 160
#define ANCHOR_Y 48
#define MAX_OBJECTS 28
#define HOOK_LIMIT 1.43f
#define TNT_PRICE 10000
#define POWER_PRICE 20000
#define POWER_MAX 10
#define TIME_PRICE 15000
#define TIME_STEP 5
#define TIME_PURCHASE_MAX 10
#define TIME_BONUS_MAX (TIME_STEP * TIME_PURCHASE_MAX)
#define TNT_MAX 9
typedef enum { TITLE, PLAY, PAUSE, SHOP, LOST } Phase;
typedef enum { SMALL_GOLD, LARGE_GOLD, ROCK, GEM, BAG, TNT,
               RED_GEM, GREEN_GEM, PURPLE_GEM, BONE, SKULL, QUESTION_BAG,
               KIND_COUNT } Kind;
typedef enum { AIM, EXTEND, RETRACT } HookState;
typedef enum { BUY_STRENGTH, BUY_TNT, BUY_TIME } Purchase;
enum {
    EV_SHOT=1, EV_GRAB=2, EV_CASH=4, EV_BLAST=8, EV_ROUND=16,
    EV_LOST=32, EV_BUY=64, EV_DENIED=128, EV_DROP=256
};
typedef struct {
    float x,y,radius,mass,angle;
    int value, active, payload;
    Kind kind;
} MineObject;
typedef struct {
    Phase phase;
    HookState hook;
    MineObject objects[MAX_OBJECTS];
    int count, level, earned, target, strength, dynamite, time_bonus;
    long long cash, total;
    int cargo, events, last_value;
    uint32_t rng;
    float angle, swing_dir, rope, time_left, notice_time, restock_time;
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
void mine_hook_point(const Mine *m, float x, float y, float *out_x, float *out_y);
int mine_take_events(Mine *m);
#endif
