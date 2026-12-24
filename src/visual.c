#include "visual.h"
#include "font.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef struct { Uint8 r,g,b; } Ink;
#define INK(a,b,c) ((Ink){a,b,c})
#define SPR 48
#define SPR_HALF 24
static SDL_Renderer *r;
static SDL_Texture *backdrop;
static Uint32 sprite[SPR*SPR]; /* 0 = transparent, else 0x00RRGGBB */
static int off_active,off_ox,off_oy;
static void ink(Ink c) { SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255); }
static void raw_box(int x,int y,int w,int h,Ink c) {
    if(w<=0 || h<=0) return;
    if(off_active) {
        Uint32 col=((Uint32)c.r<<16)|((Uint32)c.g<<8)|(Uint32)c.b;
        int x0=x+off_ox, y0=y+off_oy;
        for(int j=0;j<h;j++) for(int i=0;i<w;i++) {
            int sx=x0+i, sy=y0+j;
            if(sx>=0 && sx<SPR && sy>=0 && sy<SPR) sprite[sy*SPR+sx]=col;
        }
        return;
    }
    SDL_Rect q={x,y,w,h}; ink(c); SDL_RenderFillRect(r,&q);
}
static void box(int x,int y,int w,int h,Ink c) { raw_box(x,y,w,h,c); }
static void line(int x,int y,int xx,int yy,Ink c) {
    if(!off_active) { ink(c); SDL_RenderDrawLine(r,x,y,xx,yy); return; }
    int dx=xx>x?xx-x:x-xx, dy=yy>y?yy-y:y-yy;
    int sx=x<xx?1:-1, sy=y<yy?1:-1, err=dx-dy;
    for(;;) {
        box(x,y,1,1,c);
        if(x==xx && y==yy) break;
        int e2=2*err;
        if(e2>-dy) { err-=dy; x+=sx; }
        if(e2<dx) { err+=dx; y+=sy; }
    }
}
static void off_begin(int cx,int cy) {
    memset(sprite,0,sizeof(sprite));
    off_ox=SPR_HALF-cx; off_oy=SPR_HALF-cy; off_active=1;
}
static void off_draw(int cx,int cy,float angle) {
    off_active=0;
    float s=sinf(angle), co=cosf(angle);
    for(int dy=-SPR_HALF;dy<SPR_HALF;dy++) for(int dx=-SPR_HALF;dx<SPR_HALF;dx++) {
        int sx=(int)floorf(dx*co+dy*s+0.5f), sy=(int)floorf(-dx*s+dy*co+0.5f);
        if(sx<-SPR_HALF || sx>=SPR_HALF || sy<-SPR_HALF || sy>=SPR_HALF) continue;
        Uint32 col=sprite[(sy+SPR_HALF)*SPR+(sx+SPR_HALF)];
        if(col) raw_box(cx+dx,cy+dy,1,1,INK((int)((col>>16)&255),(int)((col>>8)&255),(int)(col&255)));
    }
}
static void disc(int x,int y,int rad,Ink c) {
    for(int j=-rad;j<=rad;j++) {
        int w=(int)sqrtf((float)(rad*rad-j*j));
        box(x-w,y+j,2*w+1,1,c);
    }
}
static void poly(const int *p,int n,Ink c) {
    int lo=p[1],hi=p[1];
    for(int i=1;i<n;i++) { if(p[2*i+1]<lo) lo=p[2*i+1]; if(p[2*i+1]>hi) hi=p[2*i+1]; }
    for(int y=lo;y<=hi;y++) {
        int hits[20],count=0;
        for(int i=0,j=n-1;i<n;j=i++) {
            int y1=p[2*j+1],y2=p[2*i+1];
            if((y1<=y && y2>y)||(y2<=y && y1>y))
                hits[count++]=p[2*j]+(y-y1)*(p[2*i]-p[2*j])/(y2-y1);
        }
        for(int i=1;i<count;i++) {
            int v=hits[i],j=i; while(j>0 && hits[j-1]>v) { hits[j]=hits[j-1]; j--; } hits[j]=v;
        }
        for(int i=0;i+1<count;i+=2) box(hits[i],y,hits[i+1]-hits[i]+1,1,c);
    }
}
static void shape(int x,int y,int rad,const int *p,int n,Ink c) {
    int q[40];
    for(int i=0;i<n;i++) { q[2*i]=x+p[2*i]*rad/10; q[2*i+1]=y+p[2*i+1]*rad/10; }
    poly(q,n,c);
}
static void text(int x,int y,int scale,const char *s,Ink c) {
    for(;*s;s++,x+=6*scale) {
        int n=-1;
        if(*s>='0'&&*s<='9') n=*s-'0';
        if(*s>='A'&&*s<='Z') n=10+*s-'A';
        if(n>=0) for(int j=0;j<7;j++) for(int i=0;i<5;i++)
            if(glyphs[n][j] & (1<<(4-i))) box(x+i*scale,y+j*scale,scale,scale,c);
        if(*s=='$') {
            for(int j=0;j<7;j++) for(int i=0;i<5;i++)
                if(glyphs[10+'S'-'A'][j] & (1<<(4-i))) box(x+i*scale,y+j*scale,scale,scale,c);
            box(x+2*scale,y-scale,scale,9*scale,c);
        }
        if(*s==':') { box(x+2*scale,y+2*scale,scale,scale,c); box(x+2*scale,y+5*scale,scale,scale,c); }
        if(*s=='-') box(x,y+3*scale,5*scale,scale,c);
        if(*s=='+') { box(x,y+3*scale,5*scale,scale,c); box(x+2*scale,y+scale,scale,5*scale,c); }
        if(*s=='!') { box(x+2*scale,y,scale,5*scale,c); box(x+2*scale,y+6*scale,scale,scale,c); }
    }
}
static unsigned hash2(int x,int y) {
    unsigned v=(unsigned)x*374761393u+(unsigned)y*668265263u;
    v=(v^(v>>13))*1274126177u; return v^(v>>16);
}
#define SKY_STARS 36
static void sky_state(int level,float *sun_y,float *moon_y,float *dim,int *stars) {
    /* 40-level seamless cycle: sunset -> moonrise -> moonset -> sunrise. */
    int c=(level-1)%40+1;
    *sun_y=32.0f; *moon_y=70.0f; *dim=1.0f; *stars=0;
    if(c<=10) {
        float t=c/10.0f;
        *sun_y=32.0f+45.0f*t; *dim=1.0f-0.70f*t;
    } else if(c<=20) {
        float t=(c-10)/10.0f;
        *sun_y=77.0f; *moon_y=60.0f-32.0f*t; *dim=0.30f;
        *stars=(int)(SKY_STARS*t+0.5f);
    } else if(c<=30) {
        float t=(c-20)/10.0f;
        *sun_y=77.0f; *moon_y=28.0f+32.0f*t; *dim=0.30f;
        *stars=(int)(SKY_STARS*(1.0f-t)+0.5f);
    } else {
        float t=(c-30)/10.0f;
        *sun_y=77.0f-45.0f*t; *dim=0.30f+0.70f*t;
    }
}
static void star_pos(int i,int *x,int *y) {
    *x=6+(int)(hash2(i,101)%308);
    *y=3+(int)(hash2(i,211)%30);
}
static Ink dim_ink(Ink c,float dim) {
    float blue=1.0f+0.30f*(1.0f-dim);
    int r=(int)(c.r*dim),g=(int)(c.g*dim),b=(int)(c.b*dim*blue);
    if(r>255) r=255; if(g>255) g=255; if(b>255) b=255;
    return INK(r,g,b);
}
static Ink background(int x,int y,float dim,float sun_y,float moon_y,int stars) {
    unsigned h=hash2(x,y); int noise=(int)(h%7)-3;
    if(y<55) {
        for(int i=0;i<stars;i++) {
            int sx,sy; star_pos(i,&sx,&sy);
            if(x==sx && y==sy) return (i%3)?INK(230,235,255):INK(255,240,185);
        }
        int my=(int)moon_y;
        int dx=x-279,dy=y-(my-2);
        if(moon_y<55 && dx*dx+dy*dy>64 && (x-275)*(x-275)+(y-my)*(y-my)<81)
            return INK(236,232,208);
        dx=x-275; dy=y-(int)sun_y;
        if(sun_y<55 && dx*dx+dy*dy<100) return INK(250,190+(h%3)*4,95);
        int ridge=39+(int)(4*sinf(x*.043f)+3*sinf(x*.082f));
        int near=48+(int)(3*sinf(x*.063f+2));
        if(y>=near) return dim_ink(INK(79+noise,66+noise,52+noise),dim);
        if(y>=ridge) return dim_ink(INK(113+noise,83+noise,60+noise),dim);
        int d=y-18; return dim_ink(INK(53+d*2+noise,63+d+noise,70+d/2+noise),dim);
    }
    int surface=55+(int)(2*sinf(x*.055f));
    if(y<surface+3) return dim_ink(INK(111+noise,77+noise,43+noise),dim);
    if(y<surface+6) return dim_ink(INK(72+noise,48+noise,34+noise),dim);
    int depth=y-55;
    int wave=(int)(4*sinf(x*.038f+y*.025f)+2*sinf(x*.08f));
    int stratum=(y+wave)/24, band=(y+wave)%24;
    int tint=(stratum&1)?5:-4;
    if(band==0 || band==1) tint-=13;
    if((h%103)<3) tint+=15;
    if((h%151)==0) return dim_ink(INK(151,98,50),dim);
    return dim_ink(INK(82-depth/9+tint+noise,53-depth/13+tint/2+noise,37-depth/20+noise),dim);
}
static int backdrop_level=-1;
static void build_backdrop(int level) {
    float sun_y,moon_y,dim; int stars;
    sky_state(level,&sun_y,&moon_y,&dim,&stars);
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,MINE_W,MINE_H,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return;
    for(int y=0;y<MINE_H;y++) for(int x=0;x<MINE_W;x++) {
        Ink c=background(x,y,dim,sun_y,moon_y,stars);
        Uint8 *p=(Uint8 *)s->pixels+y*s->pitch+x*4;
        p[0]=c.r;p[1]=c.g;p[2]=c.b;p[3]=255;
    }
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,s); SDL_FreeSurface(s);
    if(t) { if(backdrop) SDL_DestroyTexture(backdrop); backdrop=t; backdrop_level=level; }
}
int visual_init(SDL_Renderer *renderer) {
    r=renderer; backdrop=NULL; backdrop_level=-1;
    build_backdrop(1); return backdrop!=NULL;
}
void visual_close(void) { if(backdrop) SDL_DestroyTexture(backdrop); backdrop=NULL; }
static const int nugget[]={-10,1,-8,-5,-3,-9,3,-8,8,-4,10,2,6,7,-1,9,-8,6};
static const int stone[]={-10,1,-8,-6,-3,-9,4,-8,9,-3,10,4,5,9,-5,8};
static const int gem_blue[]={-9,-3,-5,-9,5,-9,10,-3,0,10};
static const int gem_red[]={-9,-5,0,-10,9,-5,9,5,0,10,-9,5};
static const int gem_green[]={-6,-10,6,-10,10,-6,10,6,6,10,-6,10,-10,6,-10,-6};
static const int gem_purple[]={0,-10,8,-1,0,10,-8,-1};
static void object(Kind k,int x,int y,int rad) {
    if(k==SMALL_GOLD || k==LARGE_GOLD) {
        shape(x+1,y+2,rad,nugget,9,INK(43,30,25));
        shape(x,y,rad,nugget,9,INK(119,70,25));
        shape(x,y-1,rad-1,nugget,9,INK(220,146,39));
        const int facet[]={-8,0,-4,-6,2,-7,5,-3,0,1,-5,3};
        shape(x,y-1,rad,facet,6,INK(255,211,84));
        line(x-rad/2,y-rad/3,x,y-rad/2,INK(255,239,151));
        if(k==LARGE_GOLD) { box(x+rad/4,y,3,2,INK(255,223,99)); box(x-3,y+rad/2,3,2,INK(177,102,27)); }
    } else if(k==ROCK) {
        shape(x+1,y+2,rad,stone,8,INK(39,31,29));
        shape(x,y,rad,stone,8,INK(76,69,65));
        const int f[]={-8,0,-5,-6,2,-7,5,-3,0,1};
        shape(x,y,rad,f,5,INK(133,119,99));
        line(x-4,y-4,x+2,y-5,INK(168,150,123));
    } else if(k==GEM || k==RED_GEM || k==GREEN_GEM || k==PURPLE_GEM) {
        const Ink colors[][3]={
            {{47,111,140},{105,222,220},{57,161,190}},
            {{143,42,55},{255,143,143},{211,64,79}},
            {{39,112,67},{144,242,147},{57,174,99}},
            {{101,58,147},{218,162,255},{156,91,211}}
        };
        int c=k==GEM?0:k==RED_GEM?1:k==GREEN_GEM?2:3;
        const int *outline[]={gem_blue,gem_red,gem_green,gem_purple};
        const int counts[]={5,6,8,4},shades[]={1,1,2,0,2,0,2,1};
        const int *p=outline[c]; int n=counts[c];
        shape(x+1,y+2,rad,p,n,INK(37,32,48));
        shape(x,y,rad,p,n,colors[c][0]);
        for(int i=0;i<n;i++) {
            int j=(i+1)%n;
            int facet[]={0,0,p[2*i],p[2*i+1],p[2*j],p[2*j+1]};
            shape(x,y,rad-1,facet,3,colors[c][shades[i]]);
        }
        box(x-rad/2,y-rad/2,2,2,INK(211,255,236));
    } else if(k==BONE) {
        /* Classic dog-bone silhouette: slender shaft with two knobs at each end. */
        Ink shadow=INK(48,35,29),bone=INK(214,199,163),light=INK(245,235,205);
        int half=rad,off=rad/2,rr=rad/3;
        box(x-half+1,y+1,2*half+1,3,shadow);
        disc(x-half+1,y-off+2,rr,shadow); disc(x-half+1,y+off+2,rr,shadow);
        disc(x+half+1,y-off+2,rr,shadow); disc(x+half+1,y+off+2,rr,shadow);
        box(x-half,y-1,2*half+1,3,bone);
        disc(x-half,y-off,rr,bone); disc(x-half,y+off,rr,bone);
        disc(x+half,y-off,rr,bone); disc(x+half,y+off,rr,bone);
        line(x-half+2,y-1,x+half-2,y-1,light);
        box(x-half-1,y-off-2,1,1,light); box(x+half-1,y-off-2,1,1,light);
    } else if(k==SKULL) {
        Ink dark=INK(55,42,34),bone=INK(198,181,143),light=INK(234,219,179);
        disc(x+1,y-1,rad,dark); box(x-5,y+2,11,8,dark);
        disc(x,y-3,rad-2,bone); box(x-4,y+1,9,7,bone);
        disc(x-3,y-2,2,dark); disc(x+4,y-2,2,dark);
        box(x,y+1,2,2,dark); line(x-3,y+5,x+4,y+5,dark);
        box(x-1,y+5,1,3,dark); box(x+2,y+5,1,3,dark);
        line(x-5,y-6,x-2,y-8,light);
    } else if(k==BAG) {
        const int bag[]={-5,-6,5,-6,8,-1,9,6,5,9,-6,9,-9,5,-8,-1};
        shape(x+1,y+2,rad,bag,8,INK(42,29,25));
        shape(x,y,rad,bag,8,INK(158,102,50));
        const int light[]={-5,-4,2,-5,5,1,4,6,-5,7,-7,3};
        shape(x,y,rad,light,6,INK(211,150,75));
        box(x-4,y-rad,8,3,INK(198,137,70)); box(x-4,y-5,8,2,INK(93,54,29));
        text(x-2,y-1,1,"$",INK(91,54,28));
    } else if(k==QUESTION_BAG) {
        const int bag[]={-5,-6,5,-6,8,-1,9,6,5,9,-6,9,-9,5,-8,-1};
        shape(x+1,y+2,rad,bag,8,INK(42,29,25));
        shape(x,y,rad,bag,8,INK(92,71,120));
        const int light[]={-5,-4,2,-5,5,1,4,6,-5,7,-7,3};
        shape(x,y,rad,light,6,INK(135,108,166));
        box(x-4,y-rad,8,3,INK(120,95,148)); box(x-4,y-5,8,2,INK(55,40,72));
        box(x-2,y-3,5,1,INK(255,226,120)); box(x+2,y-2,1,2,INK(255,226,120));
        box(x,y,2,1,INK(255,226,120)); box(x,y+1,1,1,INK(255,226,120));
        box(x,y+3,1,1,INK(255,226,120));
    } else {
        box(x-rad/2-1,y-rad+1,rad+3,2*rad,INK(49,31,26));
        box(x-rad/2,y-rad+2,rad+1,2*rad-2,INK(179,55,38));
        box(x-rad/2+1,y-rad+3,2,2*rad-4,INK(240,95,55));
        box(x-rad/2,y-3,rad+1,4,INK(236,180,82));
        line(x,y-rad+1,x+3,y-rad-3,INK(94,63,35));
        box(x+3,y-rad-4,2,2,INK(255,212,91));
    }
}
static void machinery(void) {
    Ink dark=INK(38,30,25),wood=INK(133,78,34),edge=INK(201,134,55),metal=INK(94,91,77);
    box(0,51,320,2,dark); box(0,49,320,2,metal);
    for(int x=5;x<320;x+=14) box(x,52,7,2,wood);
    box(33,42,43,6,dark); box(35,39,39,7,wood); box(35,39,39,2,edge);
    box(39,41,3,5,edge); box(65,41,3,5,edge);
    disc(42,48,4,dark); disc(66,48,4,dark);
    disc(42,48,2,metal); disc(66,48,2,metal);
    box(144,38,5,16,dark); box(145,37,3,16,wood);
    box(171,38,5,16,dark); box(172,37,3,16,wood);
    box(140,36,40,4,dark); box(141,36,38,2,edge);
    disc(160,45,9,dark); disc(160,45,7,metal); disc(160,45,5,edge); disc(160,45,2,dark);
}
static void hook_line(const Mine *m,float x,float y,float xx,float yy,Ink c) {
    float a,b,d,e;
    mine_hook_point(m,x,y,&a,&b); mine_hook_point(m,xx,yy,&d,&e);
    line((int)roundf(a),(int)roundf(b),(int)roundf(d),(int)roundf(e),c);
}
static void scene(const Mine *m) {
    if(m->level!=backdrop_level) build_backdrop(m->level);
    SDL_RenderCopy(r,backdrop,NULL,NULL);
    for(int i=0;i<m->count;i++) {
        const MineObject *o=&m->objects[i];
        if(o->active && i!=m->cargo) {
            int ix=(int)o->x,iy=(int)o->y;
            off_begin(ix,iy);
            object(o->kind,ix,iy,(int)o->radius);
            off_draw(ix,iy,o->angle);
        }
    }
    float fx,fy; mine_tip(m,&fx,&fy);
    int x=(int)fx,y=(int)fy;
    if(m->cargo>=0) {
        const MineObject *o=&m->objects[m->cargo];
        float cx,cy; mine_hook_point(m,0,o->radius+3,&cx,&cy);
        int ix=(int)roundf(cx),iy=(int)roundf(cy);
        off_begin(ix,iy);
        object(o->kind,ix,iy,(int)o->radius);
        off_draw(ix,iy,o->angle);
    }
    line(160,45,x,y,INK(35,29,25)); line(161,45,x+1,y,INK(174,145,96));
    for(int side=-1;side<=1;side+=2) {
        hook_line(m,side*4,2,side*7,7,INK(34,29,25));
        hook_line(m,side*7,7,side*3,10,INK(34,29,25));
        hook_line(m,side*4,2,side*6,7,INK(196,186,153));
    }
    box(x-2,y-2,5,5,INK(59,49,39)); box(x-1,y-2,3,2,INK(209,184,128));
    machinery();
    if(m->blast_time>0) {
        int bx=(int)m->blast_x,by=(int)m->blast_y;
        float t=1-m->blast_time/0.65f;
        disc(bx,by,(int)(4+10*t),INK(220,83,35));
        disc(bx,by,(int)(2+6*t),INK(255,201,73));
        for(int i=0;i<22;i++) {
            float a=i*2.39996f,dist=(9+(i%5)*4)*t;
            box(bx+(int)(cosf(a)*dist),by+(int)(sinf(a)*dist+8*t*t),2,2,INK(255,172,54));
        }
    }
    if(m->restock_time>0) text(110,29,1,"SUPPLY RESTORED",INK(255,224,105));
    else if(m->notice_time>0) {
        char buf[24]; snprintf(buf,sizeof(buf),"+$%d",m->last_value);
        text(127,30-(int)((0.8f-m->notice_time)*12),1,buf,INK(255,224,105));
    }
}
static void counter_text(long long value,long long limit,char *out,size_t size) {
    const char units[]="KMBTQE";
    if(value<limit) { snprintf(out,size,"%lld",value); return; }
    int unit=0;
    value/=1000;
    while(value>=1000 && unit<5) { value/=1000; unit++; }
    snprintf(out,size,"%lld%c",value,units[unit]);
}
void visual_draw(const Mine *m,const char *title,const char *subtitle,
                 const char *const *items,int count,int selected) {
    scene(m);
    static const int left[]={4,48,106,164,214,282};
    static const int offset[]={18,30,30,30,36,24};
    static const char *labels[]={"LV","GOAL","EARN","TIME","SCORE","TNT"};
    char values[6][24];
    counter_text(m->level,1000,values[0],sizeof(values[0]));
    snprintf(values[1],sizeof(values[1]),"%d",m->target);
    snprintf(values[2],sizeof(values[2]),"%d",m->earned);
    snprintf(values[3],sizeof(values[3]),"%d",(int)ceilf(m->time_left));
    counter_text(m->total,100000,values[4],sizeof(values[4]));
    snprintf(values[5],sizeof(values[5]),"%d",m->dynamite);
    box(0,0,320,18,INK(32,29,25)); box(0,17,320,1,INK(169,111,49));
    for(int i=0;i<6;i++) {
        if(i) box(left[i]-2,3,1,11,INK(85,65,43));
        text(left[i],5,1,labels[i],INK(180,151,110));
        Ink color=(i==3 && m->time_left<=10)?INK(255,102,70):INK(235,204,151);
        text(left[i]+offset[i],5,1,values[i],color);
    }
    if(title) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,20,16,12,175); SDL_Rect all={0,0,320,240}; SDL_RenderFillRect(r,&all);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        static const char *hint="A SELECT  B BACK";
        int top=32, height=47+count*18+20;
        int maxw=(int)strlen(title)*12;
        int sw=(int)strlen(subtitle)*6, hw=(int)strlen(hint)*6;
        if(sw>maxw) maxw=sw;
        if(hw>maxw) maxw=hw;
        for(int i=0;i<count;i++) {
            int iw=(int)strlen(items[i])*6+4;
            if(iw>maxw) maxw=iw;
        }
        int width=maxw+28;
        if(width<140) width=140;
        if(width>296) width=296;
        int mx=(MINE_W-width)/2;
        box(mx,top,width,height,INK(46,31,22)); box(mx+2,top+2,width-4,height-4,INK(157,100,46));
        box(mx+4,top+4,width-8,height-8,INK(57,39,27)); box(mx+8,top+6,width-16,1,INK(224,161,72));
        text(mx+14,top+13,2,title,INK(255,209,100));
        text(mx+14,top+33,1,subtitle,INK(217,179,118));
        for(int i=0;i<count;i++) {
            int y=top+47+i*18;
            if(i==selected) { box(mx+10,y,width-20,16,INK(105,70,34)); box(mx+10,y,3,16,INK(255,197,74)); }
            text(mx+20,y+4,1,items[i],i==selected?INK(255,229,150):INK(215,190,145));
        }
        text(mx+14,top+49+count*18,1,hint,INK(184,151,103));
    }
    SDL_RenderPresent(r);
}
