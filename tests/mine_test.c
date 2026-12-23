#include "../src/mine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static void setup(Mine *m) { mine_new(m,42); mine_start(m); mine_take_events(m); }
static void hook_object(Mine *m,Kind k,int value) {
    m->count=1; m->objects[0]=(MineObject){160,100,8,1,value,1,k};
    m->angle=0; m->rope=48; m->hook=EXTEND; m->cargo=-1;
    mine_update(m,.01f);
}
int main(void) {
    Mine m;
    for(unsigned seed=1;seed<100;seed++) {
        mine_new(&m,seed); mine_start(&m);
        assert(m.phase==PLAY && m.count==19 && m.target==400);
        for(int i=0;i<m.count;i++) {
            MineObject a=m.objects[i]; assert(a.active && a.x>0 && a.y<240);
            for(int j=0;j<i;j++) {
                MineObject b=m.objects[j]; float x=a.x-b.x,y=a.y-b.y,r=a.radius+b.radius;
                assert(x*x+y*y>r*r);
            }
        }
    }
    setup(&m); float t=m.time_left;
    mine_pause(&m); mine_update(&m,.5f); assert(m.time_left==t);
    mine_pause(&m); mine_fire(&m); assert(m.hook==EXTEND && (mine_take_events(&m)&EV_SHOT));
    setup(&m); hook_object(&m,SMALL_GOLD,80);
    assert(m.hook==RETRACT && m.cargo==0);
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.cash==80 && m.earned==80 && m.total==80 && !m.objects[0].active);
    setup(&m); hook_object(&m,ROCK,25);
    int stock=m.dynamite; mine_dynamite(&m);
    assert(m.cargo==-1 && !m.objects[0].active && m.dynamite==stock-1 && m.cash==0);
    setup(&m); hook_object(&m,TNT,0);
    assert(m.hook==RETRACT && !m.objects[0].active && (mine_take_events(&m)&EV_BLAST));
    setup(&m); m.target=80; hook_object(&m,SMALL_GOLD,80);
    for(int i=0;i<100 && m.phase==PLAY;i++) mine_update(&m,.05f);
    assert(m.phase==SHOP);
    m.cash=1000; assert(mine_buy(&m,BUY_STRENGTH) && m.strength==1);
    assert(mine_buy(&m,BUY_TIME) && m.time_bonus==5);
    mine_next(&m); assert(m.level==2 && m.phase==PLAY && m.time_left==56);
    m.time_left=.001f; mine_update(&m,.02f); assert(m.phase==LOST);
    setup(&m); m.level=LAST_LEVEL; m.target=80;
    hook_object(&m,GEM,80);
    for(int i=0;i<100 && m.phase==PLAY;i++) mine_update(&m,.05f);
    assert(m.phase==WON);
    puts("Mine rules passed."); return 0;
}
