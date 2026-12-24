#include "visual.h"
#include "font.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef struct { Uint8 r,g,b; } Ink;
#define INK(a,b,c) ((Ink){a,b,c})
static SDL_Renderer *r;
static SDL_Texture *backdrop;
static void ink(Ink c) { SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255); }
static void box(int x,int y,int w,int h,Ink c) {
    if(w<=0 || h<=0) return;
    SDL_Rect q={x,y,w,h}; ink(c); SDL_RenderFillRect(r,&q);
}
static void line(int x,int y,int xx,int yy,Ink c) {
    ink(c); SDL_RenderDrawLine(r,x,y,xx,yy);
}
static void disc(int x,int y,int rad,Ink c) {
    ink(c);
    for(int j=-rad;j<=rad;j++) {
        int w=(int)sqrtf((float)(rad*rad-j*j));
        SDL_RenderDrawLine(r,x-w,y+j,x+w,y+j);
    }
}
static void poly(const int *p,int n,Ink c) {
    int lo=p[1],hi=p[1];
    for(int i=1;i<n;i++) { if(p[2*i+1]<lo) lo=p[2*i+1]; if(p[2*i+1]>hi) hi=p[2*i+1]; }
    ink(c);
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
        for(int i=0;i+1<count;i+=2) SDL_RenderDrawLine(r,hits[i],y,hits[i+1],y);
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
static Ink background(int x,int y) {
    unsigned h=hash2(x,y); int noise=(int)(h%7)-3;
    if(y<55) {
        int dx=x-275,dy=y-32;
        if(dx*dx+dy*dy<100) return INK(250,190+(h%3)*4,95);
        int ridge=39+(int)(4*sinf(x*.043f)+3*sinf(x*.082f));
        int near=48+(int)(3*sinf(x*.063f+2));
        if(y>=near) return INK(79+noise,66+noise,52+noise);
        if(y>=ridge) return INK(113+noise,83+noise,60+noise);
        int d=y-18; return INK(53+d*2+noise,63+d+noise,70+d/2+noise);
    }
    int surface=55+(int)(2*sinf(x*.055f));
    if(y<surface+3) return INK(111+noise,77+noise,43+noise);
    if(y<surface+6) return INK(72+noise,48+noise,34+noise);
    int depth=y-55;
    int wave=(int)(4*sinf(x*.038f+y*.025f)+2*sinf(x*.08f));
    int stratum=(y+wave)/24, band=(y+wave)%24;
    int tint=(stratum&1)?5:-4;
    if(band==0 || band==1) tint-=13;
    if((h%103)<3) tint+=15;
    if((h%151)==0) return INK(151,98,50);
    return INK(82-depth/9+tint+noise,53-depth/13+tint/2+noise,37-depth/20+noise);
}
int visual_init(SDL_Renderer *renderer) {
    r=renderer;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,MINE_W,MINE_H,32,SDL_PIXELFORMAT_RGBA32);
    if(!s) return 0;
    for(int y=0;y<MINE_H;y++) for(int x=0;x<MINE_W;x++) {
        Ink c=background(x,y);
        Uint8 *p=(Uint8 *)s->pixels+y*s->pitch+x*4;
        p[0]=c.r;p[1]=c.g;p[2]=c.b;p[3]=255;
    }
    backdrop=SDL_CreateTextureFromSurface(r,s); SDL_FreeSurface(s);
    return backdrop!=NULL;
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
        Ink shadow=INK(48,35,29),bone=INK(197,179,140),light=INK(234,218,176);
        line(x-rad+2,y+rad,x+rad-2,y-rad+2,shadow);
        for(int d=-2;d<=2;d++) line(x-rad+2,y+rad-2+d,x+rad-2,y-rad+2+d,bone);
        disc(x-rad+2,y+rad-2,3,bone); disc(x-rad+4,y+rad,3,bone);
        disc(x+rad-2,y-rad+2,3,bone); disc(x+rad-4,y-rad,3,bone);
        line(x-rad+4,y+rad-3,x+rad-4,y-rad+2,light);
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
    SDL_RenderCopy(r,backdrop,NULL,NULL);
    for(int i=0;i<m->count;i++) {
        const MineObject *o=&m->objects[i];
        if(o->active && i!=m->cargo) object(o->kind,(int)o->x,(int)o->y,(int)o->radius);
    }
    float fx,fy; mine_tip(m,&fx,&fy);
    int x=(int)fx,y=(int)fy;
    if(m->cargo>=0) {
        const MineObject *o=&m->objects[m->cargo];
        float cx,cy; mine_hook_point(m,0,o->radius+3,&cx,&cy);
        object(o->kind,(int)roundf(cx),(int)roundf(cy),(int)o->radius);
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
        int top=32, height=47+count*18+20;
        box(38,top,244,height,INK(46,31,22)); box(40,top+2,240,height-4,INK(157,100,46));
        box(42,top+4,236,height-8,INK(57,39,27)); box(46,top+6,228,1,INK(224,161,72));
        text(52,top+13,2,title,INK(255,209,100));
        text(52,top+33,1,subtitle,INK(217,179,118));
        for(int i=0;i<count;i++) {
            int y=top+47+i*18;
            if(i==selected) { box(48,y,224,16,INK(105,70,34)); box(48,y,3,16,INK(255,197,74)); }
            text(58,y+4,1,items[i],i==selected?INK(255,229,150):INK(215,190,145));
        }
        text(52,top+49+count*18,1,"A SELECT  B BACK",INK(184,151,103));
    }
    SDL_RenderPresent(r);
}
