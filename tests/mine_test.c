#include "../src/mine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static void setup(Mine *m) { mine_new(m,42); mine_start(m); mine_take_events(m); }
static void hook_object(Mine *m,Kind k,int value) {
    m->count=4;
    m->objects[0]=(MineObject){.x=160,.y=100,.radius=8,.mass=1,.value=value,.active=1,.kind=k};
    for(int i=1;i<4;i++) m->objects[i]=(MineObject){.x=0,.y=0,.radius=0,.mass=0,.value=400,.active=1,.kind=GEM};
    m->angle=0; m->rope=48; m->hook=EXTEND; m->cargo=-1;
    mine_update(m,.01f);
}
int main(void) {
    Mine m;
    int gold_sizes=0,rock_sizes=0,gems_seen=0,large_seen=0,minerals_seen=0;
    int gem_counts=0,colors=0,bones=0,skulls=0,bags=0;
    int bag_payloads=0, bag_heavy=0, bag_light=0, angle_buckets=0;
    for(unsigned seed=1;seed<100;seed++) {
        mine_new(&m,seed); mine_start(&m);
        assert(m.phase==PLAY && m.count==22 && m.target==1000);
        int rocks=0,gems=0,field_value=0;
        for(int i=0;i<m.count;i++) {
            MineObject a=m.objects[i]; assert(a.active && a.x>0 && a.y<240);
            field_value+=a.value;
            assert(a.angle>=0.0f && a.angle<2.0f*3.14159265f);
            int bucket=(int)(a.angle*180.0f/3.14159265f)/30;
            if(bucket>=0 && bucket<12) angle_buckets|=1<<bucket;
            if(a.kind==ROCK) {
                rocks++; minerals_seen++; if(a.radius>=11) large_seen++;
                int sizes[]={5,7,9,11,13},found=0;
                for(int s=0;s<5;s++) if(a.radius==sizes[s]) { rock_sizes|=1<<s; found=1; }
                assert(found);
            }
            if(a.kind==SMALL_GOLD || a.kind==LARGE_GOLD) {
                minerals_seen++; if(a.radius>=12) large_seen++;
                int sizes[]={6,8,10,12,14},found=0;
                for(int s=0;s<5;s++) if(a.radius==sizes[s]) { gold_sizes|=1<<s; found=1; }
                assert(found);
            }
            if(a.kind==GEM || a.kind==RED_GEM || a.kind==GREEN_GEM || a.kind==PURPLE_GEM) {
                gems++; gems_seen++; assert(a.value>=450 && a.value<=800);
                colors|=a.kind==GEM?1:a.kind==RED_GEM?2:a.kind==GREEN_GEM?4:8;
            }
            if(a.kind==BONE) { bones++; assert(a.value==50 && a.radius==6 && a.mass==.5f); }
            if(a.kind==SKULL) { skulls++; assert(a.value==50 && a.radius==10); }
            if(a.kind==QUESTION_BAG) {
                bags++; assert(a.payload>=0 && a.payload<=2);
                bag_payloads|=1<<a.payload;
                assert(a.mass>=0.4f && a.mass<=2.8f);
                if(a.mass>=1.6f) bag_heavy++; else bag_light++;
                if(a.payload==1) assert(a.value>=150 && a.value<=1200);
                else assert(a.value==0);
            }
            for(int j=0;j<i;j++) {
                MineObject b=m.objects[j]; float x=a.x-b.x,y=a.y-b.y,r=a.radius+b.radius;
                assert(x*x+y*y>r*r);
            }
        }
        assert(rocks==8 && gems<=12 && field_value*10>=m.target*11);
        gem_counts|=1<<gems;
        for(int i=0;i<4;i++) for(int j=0;j<m.count;j++) if(i!=j) {
            MineObject a=m.objects[i],b=m.objects[j];
            float dx=a.x-ANCHOR_X,dy=a.y-ANCHOR_Y;
            float cx=b.x-ANCHOR_X,cy=b.y-ANCHOR_Y;
            float len=dx*dx+dy*dy,along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
            if(along>0 && along<len) assert(cross*cross>(b.radius+3)*(b.radius+3)*len);
        }
    }
    assert(gold_sizes==31 && rock_sizes==31 && gems_seen>0);
    assert(gem_counts==127 && colors==15 && bones>150 && skulls>0);
    assert(bags>0 && bag_payloads==7 && bag_heavy>0 && bag_light>0);
    assert(large_seen*5<minerals_seen && angle_buckets==4095);
    setup(&m); float t=m.time_left;
    mine_pause(&m); mine_update(&m,.5f); assert(m.time_left==t);
    mine_pause(&m); mine_fire(&m); assert(m.hook==EXTEND && (mine_take_events(&m)&EV_SHOT));
    setup(&m); hook_object(&m,SMALL_GOLD,80);
    assert(m.hook==RETRACT && m.cargo==0);
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.cash==80 && m.earned==80 && m.total==80 && !m.objects[0].active);
    setup(&m); hook_object(&m,SKULL,50);
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.cash==50 && m.earned==50 && m.total==50 && !m.objects[0].active);
    setup(&m); hook_object(&m,BONE,50);
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.cash==50 && m.earned==50 && !m.objects[0].active);
    setup(&m); hook_object(&m,ROCK,25);
    m.angle=.7f; m.rope=80;
    float blast_x,blast_y;
    mine_hook_point(&m,0,m.objects[0].radius+3,&blast_x,&blast_y);
    int stock=m.dynamite; mine_dynamite(&m);
    assert(m.cargo==-1 && !m.objects[0].active && m.dynamite==stock-1 && m.cash==0);
    assert(fabsf(m.blast_x-blast_x)<.01f && fabsf(m.blast_y-blast_y)<.01f);
    setup(&m); hook_object(&m,TNT,0);
    assert(m.hook==RETRACT && !m.objects[0].active && (mine_take_events(&m)&EV_BLAST));
    /* Slower loaded retraction, both at base strength and at max strength. */
    setup(&m); hook_object(&m,SMALL_GOLD,80);
    for(int i=0;i<14;i++) mine_update(&m,.05f);
    assert(m.cargo==0 && m.hook==RETRACT);
    setup(&m); hook_object(&m,SMALL_GOLD,80); m.strength=POWER_MAX;
    for(int i=0;i<6;i++) mine_update(&m,.05f);
    assert(m.cargo==0 && m.hook==RETRACT);
    /* Mystery bag: money, one TNT, or empty. */
    setup(&m); hook_object(&m,QUESTION_BAG,500); m.objects[0].payload=1;
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.cash==500 && m.earned==500 && m.total==500 && m.dynamite==2);
    setup(&m); hook_object(&m,QUESTION_BAG,0); m.objects[0].payload=2;
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.dynamite==3 && m.cash==0 && m.total==0);
    setup(&m); hook_object(&m,QUESTION_BAG,0); m.objects[0].payload=0;
    for(int i=0;i<100 && m.cargo>=0;i++) mine_update(&m,.05f);
    assert(m.dynamite==2 && m.cash==0 && m.total==0);
    setup(&m); m.target=80; hook_object(&m,SMALL_GOLD,80);
    for(int i=0;i<100 && m.phase==PLAY;i++) mine_update(&m,.05f);
    assert(m.phase==SHOP);
    m.cash=POWER_PRICE+TIME_PRICE; assert(mine_buy(&m,BUY_STRENGTH) && m.strength==1);
    assert(mine_buy(&m,BUY_TIME) && m.time_bonus==5);
    assert(m.cash==0);
    mine_next(&m); assert(m.level==2 && m.phase==PLAY && m.time_left==48);
    m.time_left=.001f; mine_update(&m,.02f); assert(m.phase==LOST);
    setup(&m); m.phase=SHOP; m.cash=999;
    int tnt=m.dynamite;
    assert(POWER_PRICE==5000 && TNT_PRICE==2000 && TIME_PRICE==1000);
    assert(mine_price(&m,BUY_TNT)==2000 && !mine_buy(&m,BUY_TNT) && m.cash==999);
    m.cash=2000; assert(mine_buy(&m,BUY_TNT) && m.cash==0 && m.dynamite==tnt+1);
    m.cash=2000; m.dynamite=20;
    assert(mine_buy(&m,BUY_TNT) && m.cash==0 && m.dynamite==21);
    setup(&m); m.phase=SHOP; m.cash=POWER_PRICE*POWER_MAX+TIME_PRICE*20;
    for(int i=0;i<POWER_MAX;i++) assert(mine_buy(&m,BUY_STRENGTH));
    for(int i=0;i<20;i++) assert(mine_buy(&m,BUY_TIME));
    assert(m.strength==POWER_MAX && m.time_bonus==20*TIME_STEP && m.cash==0);
    m.cash=5000;
    assert(!mine_buy(&m,BUY_STRENGTH) && mine_buy(&m,BUY_TIME) && m.cash==4000);
    assert(m.time_bonus==21*TIME_STEP);
    mine_next(&m); assert(m.strength==POWER_MAX && m.time_bonus==0 && m.time_left==43+21*TIME_STEP);
    setup(&m);
    int previous=m.count;
    for(int level=2;level<=1000;level++) {
        m.phase=SHOP; mine_next(&m);
        assert(m.level==level && m.phase==PLAY && m.count<=previous && m.count>=17);
        previous=m.count;
        int safe=0;
        for(int i=0;i<4;i++) {
            MineObject o=m.objects[i]; safe+=o.value;
            assert(fabsf(atan2f(o.x-ANCHOR_X,o.y-ANCHOR_Y))<HOOK_LIMIT);
        }
        assert(safe*20>=m.target*3 && safe<m.target);
    }
    assert(m.count==17);
    m.angle=.8f; float x1,y1,x2,y2;
    mine_hook_point(&m,0,0,&x1,&y1); mine_hook_point(&m,0,10,&x2,&y2);
    assert(x2>x1 && y2>y1);
    m.angle=-.8f; mine_hook_point(&m,0,0,&x1,&y1); mine_hook_point(&m,0,10,&x2,&y2);
    assert(x2<x1 && y2>y1);
    setup(&m); hook_object(&m,ROCK,25);
    for(int i=1;i<4;i++) m.objects[i].active=0;
    mine_dynamite(&m);
    assert(m.objects[0].active && m.objects[0].kind==LARGE_GOLD && m.objects[0].value>=(m.target*3+15)/20);
    assert(m.restock_time>0 && m.objects[0].angle>=0.0f && m.objects[0].angle<2.0f*3.14159265f);
    puts("Mine rules passed."); return 0;
}
