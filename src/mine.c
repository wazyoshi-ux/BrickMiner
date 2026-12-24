#include "mine.h"
#include <math.h>
#include <limits.h>
#include <string.h>

static const float gold_r[]={6,8,10,12,14}, gold_m[]={.45f,.75f,1.25f,2.1f,3.2f};
static const float rock_r[]={5,7,9,11,13}, rock_m[]={.9f,1.5f,2.5f,3.8f,5.5f};
static const int gold_lo[]={45,75,125,200,300}, gold_hi[]={75,120,190,290,400};
static const int rock_lo[]={10,15,20,30,40}, rock_hi[]={20,30,40,50,65};
static int capped_level(const Mine *m,int cap) { return m->level>cap?cap:m->level; }
static uint32_t next(Mine *m) {
    uint32_t x=m->rng; x^=x<<13; x^=x>>17; x^=x<<5;
    return m->rng=x;
}
static int range(Mine *m,int lo,int hi) { return lo+(int)(next(m)%(uint32_t)(hi-lo+1)); }
static int value_for(Mine *m,Kind k) {
    switch(k) {
    case GEM: case RED_GEM: case GREEN_GEM: case PURPLE_GEM: return range(m,450,800);
    case BAG: return range(m,35,250);
    case BONE: case SKULL: return 50;
    default: return 0;
    }
}
static void mineral(Mine *m,MineObject *o,Kind k,int safe) {
    o->payload=0;
    if(k==SMALL_GOLD || k==ROCK) {
        int tier;
        if(safe) tier=range(m,1,2);
        else {
            int roll=range(m,0,99);
            if(k==ROCK) tier=roll<24?0:roll<60?1:roll<89?2:roll<98?3:4;
            else tier=roll<24?0:roll<59?1:roll<86?2:roll<97?3:4;
        }
        if(k==ROCK) {
            o->kind=ROCK; o->radius=rock_r[tier]; o->mass=rock_m[tier];
            o->value=range(m,rock_lo[tier],rock_hi[tier]);
        } else {
            o->kind=tier>=2?LARGE_GOLD:SMALL_GOLD;
            o->radius=gold_r[tier]; o->mass=gold_m[tier];
            o->value=range(m,gold_lo[tier],gold_hi[tier]);
        }
    } else if(k==QUESTION_BAG) {
        /* Mystery bag: money, one TNT, or nothing. Weight is independent of contents. */
        int roll=range(m,0,99);
        o->kind=k; o->radius=9;
        o->payload=roll<60?1:roll<80?2:0;
        o->value=o->payload==1?range(m,150,1200):0;
        o->mass=0.4f+range(m,0,100)*0.024f;
    } else {
        o->kind=k;
        int gem=k==GEM || k==RED_GEM || k==GREEN_GEM || k==PURPLE_GEM;
        o->radius=gem?8:k==BONE?6:k==SKULL?10:9;
        o->mass=gem?.6f:k==BONE?.5f:k==SKULL?1.6f:k==BAG?1.8f:1.2f;
        o->value=value_for(m,k);
    }
    o->angle=range(m,0,359)*3.14159265f/180.0f;
    o->active=1;
}
static int blocks_safe_deposit(float x,float y,const MineObject *deposit) {
    float dx=deposit->x-ANCHOR_X,dy=deposit->y-ANCHOR_Y;
    float cx=x-ANCHOR_X,cy=y-ANCHOR_Y,len2=dx*dx+dy*dy;
    float along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
    /* Leave room for the hook around the line to each protected deposit. */
    return along>0 && along<len2 && cross*cross<17*17*len2;
}
static void populate(Mine *m) {
    /* Four top deposits always have a clear path from the winch. */
    int slots[28]={0,2,4,6}, n=4;
    for(int i=0;i<28;i++) if(i!=0 && i!=2 && i!=4 && i!=6) slots[n++]=i;
    for(int i=27;i>4;i--) {
        int j=range(m,4,i), t=slots[i]; slots[i]=slots[j]; slots[j]=t;
    }
    for(int i=0;i<4;i++) {
        MineObject *o=&m->objects[i];
        o->x=(float)(23+i*90); o->y=77;
        mineral(m,o,SMALL_GOLD,1);
        if(o->value<(m->target*3+15)/20) o->value=(m->target*3+15)/20;
        o->active=1;
    }
    float xs[24],ys[24]; int candidates=0;
    for(int i=4;i<28;i++) {
        int slot=slots[i];
        float x=(float)(23+(slot%7)*45+range(m,-3,3));
        float y=(float)(77+(slot/7)*46+range(m,-3,3));
        int blocked=0;
        for(int j=0;j<4;j++) if(blocks_safe_deposit(x,y,&m->objects[j])) blocked=1;
        if(!blocked) { xs[candidates]=x; ys[candidates]=y; candidates++; }
    }
    int extra=18-(capped_level(m,11)-1)/2;
    if(extra>candidates) extra=candidates;
    int gems=range(m,0,6), rocks=(extra*2+2)/5+1, bones=(extra+3)/6;
    if(gems>extra) gems=extra;
    if(rocks>extra-gems) rocks=extra-gems;
    if(bones>extra-gems-rocks) bones=extra-gems-rocks;
    m->count=4+extra;
    for(int i=0;i<extra;i++) {
        Kind k;
        int category=range(m,0,extra-i-1);
        if(category<rocks) { k=ROCK; rocks--; }
        else if(category<rocks+gems) {
            const Kind colors[]={GEM,RED_GEM,GREEN_GEM,PURPLE_GEM};
            k=colors[range(m,0,3)]; gems--;
        }
        else if(category<rocks+gems+bones) { k=BONE; bones--; }
        else {
            int roll=range(m,0,99);
            k=roll<50?SMALL_GOLD:roll<64?BAG:roll<78?SKULL:roll<88?TNT:QUESTION_BAG;
        }
        MineObject *o=&m->objects[i+4];
        o->x=xs[i]; o->y=ys[i]; mineral(m,o,k,0);
    }
}
static void guarantee_value(Mine *m) {
    /* Keep every level solvable: replace zero-value junk and the low-value
       bones/skulls with gems until the field holds at least 110% of the target.
       Rocks and valuable minerals are left untouched. */
    static const Kind colors[]={GEM,RED_GEM,GREEN_GEM,PURPLE_GEM};
    int need=m->target+m->target/10, have=0;
    for(int i=0;i<m->count;i++) if(m->objects[i].active) have+=m->objects[i].value;
    for(int i=4;i<m->count && have<need;i++) {
        MineObject *o=&m->objects[i];
        if(o->value>0 && o->kind!=BONE && o->kind!=SKULL) continue;
        have-=o->value;
        o->kind=colors[range(m,0,3)]; o->radius=8; o->mass=.6f; o->payload=0;
        o->value=range(m,450,800);
        have+=o->value;
    }
}
static void ensure_supply(Mine *m) {
    /* Restore a reachable top deposit only if the 60% guaranteed supply is broken. */
    int min_each=(m->target*3+15)/20;
    int available=m->earned;
    for(int i=0;i<4;i++) if(m->objects[i].active) available+=m->objects[i].value;
    if(available>=min_each*4) return;
    for(int i=0;i<4;i++) if(!m->objects[i].active) {
        MineObject *o=&m->objects[i];
        o->kind=LARGE_GOLD; o->x=(float)(23+i*90); o->y=77;
        o->radius=gold_r[2]; o->mass=gold_m[2];
        o->value=min_each; o->active=1; o->payload=0;
        o->angle=range(m,0,359)*3.14159265f/180.0f;
        m->restock_time=1.5f;
        return;
    }
}
void mine_new(Mine *m,uint32_t seed) {
    memset(m,0,sizeof(*m)); m->rng=seed?seed:1;
    m->level=1; m->dynamite=2; m->cargo=-1; m->phase=TITLE;
}
void mine_start(Mine *m) {
    m->phase=PLAY; m->hook=AIM; m->angle=-1.3f; m->swing_dir=1;
    m->rope=8; m->cargo=-1; m->earned=0; m->target=1000+180*(capped_level(m,11)-1);
    m->time_left=(float)(42+(capped_level(m,20)-1)+m->time_bonus); m->time_bonus=0;
    m->notice_time=0; m->blast_time=0; m->restock_time=0; populate(m); guarantee_value(m);
}
void mine_tip(const Mine *m,float *x,float *y) {
    *x=ANCHOR_X+sinf(m->angle)*m->rope;
    *y=ANCHOR_Y+cosf(m->angle)*m->rope;
}
void mine_hook_point(const Mine *m,float x,float y,float *out_x,float *out_y) {
    float tx,ty; mine_tip(m,&tx,&ty);
    float c=cosf(m->angle),s=sinf(m->angle);
    *out_x=tx+c*x+s*y; *out_y=ty-s*x+c*y;
}
void mine_fire(Mine *m) {
    if(m->phase==PLAY && m->hook==AIM) { m->hook=EXTEND; m->events|=EV_SHOT; }
}
void mine_dynamite(Mine *m) {
    if(m->phase!=PLAY || m->hook!=RETRACT || m->cargo<0 || !m->dynamite) return;
    MineObject *o=&m->objects[m->cargo];
    mine_hook_point(m,0,o->radius+3,&m->blast_x,&m->blast_y);
    m->blast_time=0.65f;
    o->active=0; m->cargo=-1; --m->dynamite;
    m->events|=EV_BLAST|EV_DROP;
    ensure_supply(m);
}
void mine_pause(Mine *m) {
    if(m->phase==PLAY) m->phase=PAUSE;
    else if(m->phase==PAUSE) m->phase=PLAY;
}
static void blast(Mine *m,int index) {
    MineObject *hit=&m->objects[index];
    m->blast_x=hit->x; m->blast_y=hit->y; m->blast_time=0.65f;
    for(int i=0;i<m->count;i++) {
        MineObject *o=&m->objects[i];
        float dx=o->x-hit->x,dy=o->y-hit->y;
        if(o->active && dx*dx+dy*dy<=32*32) o->active=0;
    }
    m->cargo=-1; m->hook=RETRACT; m->events|=EV_BLAST;
    ensure_supply(m);
}
static void tick(Mine *m,float dt) {
    m->time_left-=dt;
    m->notice_time=fmaxf(0,m->notice_time-dt);
    m->restock_time=fmaxf(0,m->restock_time-dt);
    m->blast_time=fmaxf(0,m->blast_time-dt);
    if(m->time_left<=0) {
        m->time_left=0; m->phase=LOST; m->events|=EV_LOST; return;
    }
    if(m->hook==AIM) {
        m->angle+=m->swing_dir*(0.78f+0.015f*(capped_level(m,9)-1))*dt;
        if(m->angle>HOOK_LIMIT) { m->angle=HOOK_LIMIT; m->swing_dir=-1; }
        if(m->angle< -HOOK_LIMIT) { m->angle=-HOOK_LIMIT; m->swing_dir=1; }
    } else if(m->hook==EXTEND) {
        m->rope+=105*dt;
        float x,y; mine_tip(m,&x,&y);
        if(x<5 || x>315 || y>232) { m->hook=RETRACT; return; }
        int hit=-1; float nearest=1e9f;
        for(int i=0;i<m->count;i++) {
            MineObject *o=&m->objects[i];
            if(!o->active) continue;
            float dx=x-o->x,dy=y-o->y,d=dx*dx+dy*dy,rad=o->radius+3;
            if(d<=rad*rad && d<nearest) { hit=i; nearest=d; }
        }
        if(hit>=0) {
            if(m->objects[hit].kind==TNT) blast(m,hit);
            else { m->cargo=hit; m->hook=RETRACT; m->events|=EV_GRAB; }
        }
    } else {
        float mass=m->cargo>=0?m->objects[m->cargo].mass:0;
        float speed=(m->cargo>=0?80.0f*(1+0.12f*m->strength)/(1+0.55f*mass):130.0f);
        m->rope-=speed*dt;
        if(m->rope<=8) {
            m->rope=8; m->hook=AIM;
            if(m->cargo>=0) {
                MineObject *o=&m->objects[m->cargo];
                if(o->kind==QUESTION_BAG && o->payload==2) {
                    ++m->dynamite;
                    m->events|=EV_BUY;
                } else if(o->value>0) {
                    if(m->cash<=LLONG_MAX-o->value) m->cash+=o->value;
                    m->earned+=o->value;
                    if(m->total<=LLONG_MAX-o->value) m->total+=o->value;
                    m->last_value=o->value; m->notice_time=0.8f;
                    m->events|=EV_CASH;
                }
                o->active=0; m->cargo=-1;
                if(m->earned>=m->target) {
                    m->phase=SHOP; m->events|=EV_ROUND;
                }
            }
        }
    }
}
void mine_update(Mine *m,float dt) {
    if(dt<=0 || dt>1 || m->phase!=PLAY) return;
    /* Small steps prevent the hook passing through a small object. */
    while(dt>0 && m->phase==PLAY) {
        float step=dt>1.0f/120.0f?1.0f/120.0f:dt;
        tick(m,step); dt-=step;
    }
}
int mine_price(const Mine *m,Purchase p) {
    (void)m;
    if(p==BUY_STRENGTH) return POWER_PRICE;
    if(p==BUY_TNT) return TNT_PRICE;
    if(p==BUY_TIME) return TIME_PRICE;
    return 0;
}
int mine_buy(Mine *m,Purchase p) {
    int price=mine_price(m,p);
    if(m->phase!=SHOP || p<BUY_STRENGTH || p>BUY_TIME || m->cash<price ||
       (p==BUY_STRENGTH && m->strength>=POWER_MAX)) {
        m->events|=EV_DENIED; return 0;
    }
    m->cash-=price;
    if(p==BUY_STRENGTH) ++m->strength;
    if(p==BUY_TNT) ++m->dynamite;
    if(p==BUY_TIME) m->time_bonus+=TIME_STEP;
    m->events|=EV_BUY; return 1;
}
void mine_next(Mine *m) {
    if(m->phase==SHOP) { if(m->level<INT_MAX) ++m->level; mine_start(m); }
}
int mine_take_events(Mine *m) { int e=m->events; m->events=0; return e; }
