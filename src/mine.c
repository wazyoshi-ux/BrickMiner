#include "mine.h"
#include <math.h>
#include <limits.h>
#include <string.h>

static const float radii[]={7,13,10,8,9,9};
static const float masses[]={0.7f,3.0f,5.0f,0.6f,1.8f,1.2f};
static int capped_level(const Mine *m,int cap) { return m->level>cap?cap:m->level; }
static uint32_t next(Mine *m) {
    uint32_t x=m->rng; x^=x<<13; x^=x>>17; x^=x<<5;
    return m->rng=x;
}
static int range(Mine *m,int lo,int hi) { return lo+(int)(next(m)%(uint32_t)(hi-lo+1)); }
static int value_for(Mine *m,Kind k) {
    switch(k) {
    case SMALL_GOLD: return range(m,55,95);
    case LARGE_GOLD: return range(m,190,300);
    case ROCK: return range(m,15,45);
    case GEM: return range(m,180,260);
    case BAG: return range(m,35,250);
    default: return 0;
    }
}
static int blocks_safe_deposit(float x,float y,const MineObject *deposit) {
    float dx=deposit->x-ANCHOR_X,dy=deposit->y-ANCHOR_Y;
    float cx=x-ANCHOR_X,cy=y-ANCHOR_Y,len2=dx*dx+dy*dy;
    float along=cx*dx+cy*dy,cross=cx*dy-cy*dx;
    /* Leave room for the hook around the line to each protected deposit. */
    return along>0 && along<len2 && cross*cross<16*16*len2;
}
static void populate(Mine *m) {
    /* Four top deposits always have a clear path from the winch. */
    int slots[28]={0,2,4,6}, n=4;
    for(int i=0;i<28;i++) if(i!=0 && i!=2 && i!=4 && i!=6) slots[n++]=i;
    for(int i=27;i>4;i--) {
        int j=range(m,4,i), t=slots[i]; slots[i]=slots[j]; slots[j]=t;
    }
    for(int i=0;i<4;i++) {
        Kind k=i==2?GEM:LARGE_GOLD;
        MineObject *o=&m->objects[i];
        o->kind=k; o->radius=radii[k]; o->mass=masses[k];
        o->x=(float)(23+i*90); o->y=77;
        o->value=value_for(m,k);
        if(o->value<(m->target+3)/4) o->value=(m->target+3)/4;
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
    int extra=15-(capped_level(m,21)-1)/2;
    if(extra>candidates) extra=candidates;
    int rocks=(extra*2+2)/5;
    m->count=4+extra;
    for(int i=0;i<extra;i++) {
        Kind k;
        if(range(m,0,extra-i-1)<rocks) { k=ROCK; rocks--; }
        else {
            int roll=range(m,0,99);
            k=roll<50?SMALL_GOLD:roll<73?LARGE_GOLD:roll<87?GEM:roll<96?BAG:TNT;
        }
        MineObject *o=&m->objects[i+4];
        o->kind=k; o->radius=radii[k]; o->mass=masses[k];
        o->x=xs[i]; o->y=ys[i]; o->value=value_for(m,k); o->active=1;
    }
}
static void ensure_supply(Mine *m) {
    /* Restore a reachable deposit if explosives have made the target impossible. */
    int available=m->earned;
    for(int i=0;i<4;i++) if(m->objects[i].active) available+=m->objects[i].value;
    if(available>=m->target) return;
    for(int i=0;i<4;i++) if(!m->objects[i].active) {
        MineObject *o=&m->objects[i];
        o->kind=GEM; o->x=(float)(23+i*90); o->y=77;
        o->radius=radii[GEM]; o->mass=masses[GEM];
        o->value=m->target-available; o->active=1; m->restock_time=1.5f;
        return;
    }
}
void mine_new(Mine *m,uint32_t seed) {
    memset(m,0,sizeof(*m)); m->rng=seed?seed:1;
    m->level=1; m->dynamite=2; m->cargo=-1; m->phase=TITLE;
}
void mine_start(Mine *m) {
    m->phase=PLAY; m->hook=AIM; m->angle=-1.3f; m->swing_dir=1;
    m->rope=8; m->cargo=-1; m->earned=0; m->target=650+120*(capped_level(m,10)-1);
    m->time_left=(float)(60+2*(capped_level(m,9)-1)+m->time_bonus); m->time_bonus=0;
    m->notice_time=0; m->blast_time=0; m->restock_time=0; populate(m);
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
        m->rope+=145*dt;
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
        float speed=(m->cargo>=0?110.0f*(1+0.20f*m->strength)/(1+0.55f*mass):150.0f);
        m->rope-=speed*dt;
        if(m->rope<=8) {
            m->rope=8; m->hook=AIM;
            if(m->cargo>=0) {
                MineObject *o=&m->objects[m->cargo];
                if(m->cash<=LLONG_MAX-o->value) m->cash+=o->value;
                m->earned+=o->value;
                if(m->total<=LLONG_MAX-o->value) m->total+=o->value;
                m->last_value=o->value; m->notice_time=0.8f;
                o->active=0; m->cargo=-1; m->events|=EV_CASH;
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
    if(p==BUY_STRENGTH) return 150+80*m->strength;
    if(p==BUY_DYNAMITE) return 65;
    if(p==BUY_TIME) return 90;
    return 0;
}
int mine_buy(Mine *m,Purchase p) {
    int price=mine_price(m,p);
    if(m->phase!=SHOP || p<BUY_STRENGTH || p>BUY_TIME || m->cash<price ||
       (p==BUY_STRENGTH && m->strength>=3) ||
       (p==BUY_DYNAMITE && m->dynamite>=9) ||
       (p==BUY_TIME && m->time_bonus>=15)) {
        m->events|=EV_DENIED; return 0;
    }
    m->cash-=price;
    if(p==BUY_STRENGTH) ++m->strength;
    if(p==BUY_DYNAMITE) ++m->dynamite;
    if(p==BUY_TIME) m->time_bonus+=5;
    m->events|=EV_BUY; return 1;
}
void mine_next(Mine *m) {
    if(m->phase==SHOP) { if(m->level<INT_MAX) ++m->level; mine_start(m); }
}
int mine_take_events(Mine *m) { int e=m->events; m->events=0; return e; }
