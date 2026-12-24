#include "../src/mine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static void setup(Mine *m) { mine_new(m,42); mine_start(m); mine_take_events(m); }
static void hook_object(Mine *m,Kind k,int value) {
    m->count=4; m->objects[0]=(MineObject){160,100,8,1,value,1,k};
    for(int i=1;i<4;i++) m->objects[i]=(MineObject){0,0,0,0,400,1,GEM};
    m->angle=0; m->rope=48; m->hook=EXTEND; m->cargo=-1;
    mine_update(m,.01f);
}
int main(void) {
    Mine m;
    for(unsigned seed=1;seed<100;seed++) {
        mine_new(&m,seed); mine_start(&m);
        assert(m.phase==PLAY && m.count==19 && m.target==650);
        int rocks=0;
        for(int i=0;i<m.count;i++) {
            MineObject a=m.objects[i]; assert(a.active && a.x>0 && a.y<240);
            if(a.kind==ROCK) rocks++;
            for(int j=0;j<i;j++) {
                MineObject b=m.objects[j]; float x=a.x-b.x,y=a.y-b.y,r=a.radius+b.radius;
                assert(x*x+y*y>r*r);
            }
        }
        assert(rocks==6);
        for(int i=0;i<4;i++) for(int j=0;j<m.count;j++) if(i!=j) {
            MineObject a=m.objects[i],b=m.objects[j];
            float dx=a.x-ANCHOR_X,dy=a.y-ANCHOR_Y;
            float cx=b.x-ANCHOR_X,cy=b.y-ANCHOR_Y;
            float len=dx*dx+dy*dy,along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
            if(along>0 && along<len) assert(cross*cross>(b.radius+3)*(b.radius+3)*len);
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
    m.angle=.7f; m.rope=80;
    float blast_x,blast_y;
    mine_hook_point(&m,0,m.objects[0].radius+3,&blast_x,&blast_y);
    int stock=m.dynamite; mine_dynamite(&m);
    assert(m.cargo==-1 && !m.objects[0].active && m.dynamite==stock-1 && m.cash==0);
    assert(fabsf(m.blast_x-blast_x)<.01f && fabsf(m.blast_y-blast_y)<.01f);
    setup(&m); hook_object(&m,TNT,0);
    assert(m.hook==RETRACT && !m.objects[0].active && (mine_take_events(&m)&EV_BLAST));
    setup(&m); m.target=80; hook_object(&m,SMALL_GOLD,80);
    for(int i=0;i<100 && m.phase==PLAY;i++) mine_update(&m,.05f);
    assert(m.phase==SHOP);
    m.cash=1000; assert(mine_buy(&m,BUY_STRENGTH) && m.strength==1);
    assert(mine_buy(&m,BUY_TIME) && m.time_bonus==5);
    mine_next(&m); assert(m.level==2 && m.phase==PLAY && m.time_left==67);
    m.time_left=.001f; mine_update(&m,.02f); assert(m.phase==LOST);
    setup(&m);
    int previous=m.count;
    for(int level=2;level<=1000;level++) {
        m.phase=SHOP; mine_next(&m);
        assert(m.level==level && m.phase==PLAY && m.count<=previous && m.count>=9);
        previous=m.count;
        int safe=0;
        for(int i=0;i<4;i++) {
            MineObject o=m.objects[i]; safe+=o.value;
            assert(fabsf(atan2f(o.x-ANCHOR_X,o.y-ANCHOR_Y))<HOOK_LIMIT);
        }
        assert(safe>=m.target);
    }
    assert(m.count==9);
    m.angle=.8f; float x1,y1,x2,y2;
    mine_hook_point(&m,0,0,&x1,&y1); mine_hook_point(&m,0,10,&x2,&y2);
    assert(x2>x1 && y2>y1);
    m.angle=-.8f; mine_hook_point(&m,0,0,&x1,&y1); mine_hook_point(&m,0,10,&x2,&y2);
    assert(x2<x1 && y2>y1);
    setup(&m); hook_object(&m,ROCK,25);
    for(int i=1;i<4;i++) m.objects[i].active=0;
    mine_dynamite(&m);
    assert(m.objects[0].active && m.objects[0].kind==GEM && m.objects[0].value>=m.target);
    assert(m.restock_time>0);
    puts("Mine rules passed."); return 0;
}
