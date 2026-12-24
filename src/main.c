#define SDL_MAIN_HANDLED
#include <SDL.h>
#define BRICK_MENU_UNIT 1
#include "brick_menu.h"
#include "mine.h"
#include "audio.h"
#include "visual.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Mine mine;
static int running=1,selected,sound=1,music=1,help;
static long long best;
static char bestpath[1024],settingspath[1024];
static SDL_Joystick *joy;
static int axis_latch;
static void paths(void) {
    const char *dir=getenv("GOLD_SAVE_DIR"); if(!dir || !*dir) dir=".";
    snprintf(bestpath,sizeof(bestpath),"%s/gold-miner-best.txt",dir);
    snprintf(settingspath,sizeof(settingspath),"%s/gold-miner-settings.txt",dir);
}
static void load(void) {
    FILE *f=fopen(bestpath,"r");
    if(f) { if(fscanf(f,"%lld",&best)!=1 || best<0) best=0; fclose(f); }
    f=fopen(settingspath,"r");
    if(f) { int s=1,m=1; if(fscanf(f,"%d %d",&s,&m)==2) { sound=!!s; music=!!m; } fclose(f); }
}
static void save_settings(void) {
    FILE *f=fopen(settingspath,"w");
    if(f) { fprintf(f,"%d %d\n",sound,music); fclose(f); }
}
static void save_best(void) {
    if(mine.total<=best) return;
    best=mine.total; FILE *f=fopen(bestpath,"w");
    if(f) { fprintf(f,"%lld\n",best); fclose(f); }
}
static void title(void) {
    mine_new(&mine,(uint32_t)time(NULL)); mine_start(&mine);
    mine.phase=TITLE; selected=0; mine.events=0;
}
static void start(void) {
    mine_new(&mine,SDL_GetTicks()^(uint32_t)time(NULL)); mine_start(&mine);
    selected=0; audio_play(S_ROUND);
}
/* Unified menu: main action, sound, music, secondary actions, EXIT last. */
static int menu_count(void) {
    if(help) return 5;
    if(mine.phase==PAUSE || mine.phase==SHOP) return 6;
    return 5; /* TITLE, LOST */
}
static void back(void) {
    if(help) { help=0; selected=BM_SLOT_ALT; return; }
    if(mine.phase==PLAY || mine.phase==PAUSE) { mine_pause(&mine); selected=0; }
    else if(mine.phase==TITLE) running=0; /* B leaves the game */
    else title();
}
static void confirm(void) {
    if(help) { back(); return; }
    if(mine.phase==PLAY) { mine_fire(&mine); return; }
    if((mine.phase==TITLE || mine.phase==PAUSE || mine.phase==LOST) &&
       (selected==BM_SLOT_SOUND || selected==BM_SLOT_MUSIC)) {
        if(selected==BM_SLOT_SOUND) sound=!sound; else music=!music;
        audio_settings(sound,music); save_settings(); audio_play(S_BUY); return;
    }
    if(selected==BM_EXIT_INDEX(menu_count())) { running=0; return; }
    if(mine.phase==TITLE) {
        if(selected==BM_SLOT_MAIN) start();
        else if(selected==BM_SLOT_ALT) { help=1; audio_play(S_BUY); }
    } else if(mine.phase==PAUSE) {
        if(selected==BM_SLOT_MAIN) { mine_pause(&mine); selected=0; }
        else if(selected==BM_SLOT_ALT) start(); /* RESTART */
        else if(selected==4) title();
    } else if(mine.phase==LOST) {
        if(selected==BM_SLOT_MAIN) start();
        else if(selected==BM_SLOT_ALT) title();
    } else if(mine.phase==SHOP) {
        if(selected==BM_SLOT_MAIN) { mine_next(&mine); selected=0; audio_play(S_ROUND); }
        else if(selected>=1 && selected<=3) mine_buy(&mine,(Purchase)(selected-1));
        else if(selected==4) title();
    }
}
static void move_menu(int d) {
    if(help || mine.phase==PLAY) return;
    int n=menu_count(); selected=(selected+n+d)%n;
}
static void down(void) {
    if(mine.phase==PLAY) confirm(); else move_menu(1);
}
static void menu_draw(void) {
    if(mine.phase==PLAY && !help) { visual_draw(&mine,NULL,NULL,NULL,0,0); return; }
    const char *items[BM_ROW_MAX],*heading,*sub;
    char subtitle[80],prices[3][40];
    int count=menu_count();
    if(help) {
        const char *guide[]={"A OR DOWN FIRES HOOK","B USES DYNAMITE","REACH THE GOAL IN TIME",
                            "SHOP BETWEEN ROUNDS","B TO RETURN"};
        visual_draw(&mine,"HOW TO PLAY","FIELD GUIDE",guide,5,-1); return;
    }
    if(mine.phase==TITLE || mine.phase==PAUSE || mine.phase==LOST) {
        items[BM_SLOT_SOUND]=sound?BM_LABEL_SOUND_ON:BM_LABEL_SOUND_OFF;
        items[BM_SLOT_MUSIC]=music?BM_LABEL_MUSIC_ON:BM_LABEL_MUSIC_OFF;
    }
    if(mine.phase==TITLE || mine.phase==PAUSE) {
        heading=mine.phase==TITLE?"GOLD MINER":"PAUSED";
        if(mine.phase==TITLE) snprintf(subtitle,sizeof(subtitle),"BEST $%lld  A TO START",best);
        else snprintf(subtitle,sizeof(subtitle),"ROUND %d",mine.level);
        sub=subtitle;
        items[BM_SLOT_MAIN]=mine.phase==TITLE?BM_LABEL_START:BM_LABEL_RESUME;
        items[3]=mine.phase==TITLE?"HOW TO PLAY":BM_LABEL_RESTART;
        items[4]=mine.phase==TITLE?BM_LABEL_EXIT:BM_LABEL_TITLE;
        if(mine.phase==PAUSE) items[5]=BM_LABEL_EXIT;
    } else if(mine.phase==SHOP) {
        heading="SUPPLY SHOP"; snprintf(subtitle,sizeof(subtitle),"CASH $%lld  NEXT ROUND",mine.cash); sub=subtitle;
        items[0]="NEXT LEVEL";
        if(mine.strength>=POWER_MAX) snprintf(prices[0],40,"POWER MAX");
        else snprintf(prices[0],40,"POWER $%d %d",mine_price(&mine,BUY_STRENGTH),POWER_MAX-mine.strength);
        snprintf(prices[1],40,"TNT $%d",mine_price(&mine,BUY_TNT));
        snprintf(prices[2],40,"TIME +%d $%d",TIME_STEP,mine_price(&mine,BUY_TIME));
        for(int i=0;i<3;i++) items[i+1]=prices[i];
        items[4]=BM_LABEL_TITLE; items[5]=BM_LABEL_EXIT;
    } else {
        heading="GAME OVER";
        snprintf(subtitle,sizeof(subtitle),"SCORE %lld  BEST %lld",mine.total,best); sub=subtitle;
        items[BM_SLOT_MAIN]=BM_LABEL_RETRY;
        items[3]=BM_LABEL_TITLE; items[4]=BM_LABEL_EXIT;
    }
    visual_draw(&mine,heading,sub,items,count,selected);
}
static void events(void) {
    int e=mine_take_events(&mine);
    if(e&EV_CASH) save_best();
    if(e&EV_BLAST) audio_play(S_BLAST);
    else if(e&EV_LOST) audio_play(S_LOST);
    else if(e&EV_ROUND) audio_play(S_ROUND);
    else if(e&EV_CASH) audio_play(S_CASH);
    else if(e&EV_GRAB) audio_play(S_GRAB);
    else if(e&EV_SHOT) audio_play(S_SHOT);
    else if(e&EV_BUY) audio_play(S_BUY);
    else if(e&EV_DENIED) audio_play(S_DENIED);
}
static void axis(int value) {
    int sign=value< -BM_AXIS_THRESHOLD?-1:value>BM_AXIS_THRESHOLD?1:0;
    if(sign && sign!=axis_latch) { if(sign>0) down(); else move_menu(-1); }
    axis_latch=sign;
}
int main(int argc,char **argv) {
    int smoke=argc>1 && strcmp(argv[1],"--smoke-test")==0;
    paths(); load(); SDL_SetMainReady(); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)<0) {
        fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1;
    }
    Uint32 flags=getenv("GOLD_FULLSCREEN")?SDL_WINDOW_FULLSCREEN_DESKTOP:0;
    SDL_Window *win=SDL_CreateWindow("Gold Miner",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,flags);
    if(!win) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    SDL_Renderer *r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r) r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!r) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(r,MINE_W,MINE_H);
    if(!visual_init(r)) { fprintf(stderr,"Texture: %s\n",SDL_GetError()); SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    audio_init(); audio_settings(sound,music);
    if(SDL_NumJoysticks()>0) joy=SDL_JoystickOpen(0);
    SDL_JoystickEventState(SDL_ENABLE);
    title(); Uint32 last=SDL_GetTicks(); int frames=0;
    while(running) {
        if(smoke) {
            if(frames==0) { confirm(); if(mine.phase!=PLAY) return 2; }
            if(frames==1) { confirm(); if(mine.hook!=EXTEND) return 2; back(); if(mine.phase!=PAUSE) return 2; }
            if(frames==2) { back(); if(mine.phase!=PLAY) return 2; }
            if(frames==3) { mine.phase=SHOP; selected=0; }
            if(frames==4) { confirm(); if(mine.phase!=PLAY || mine.level!=2) return 2; }
        }
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_KEYDOWN && !e.key.repeat) switch(e.key.keysym.sym) {
            case SDLK_UP: case SDLK_w: move_menu(-1); break;
            case SDLK_DOWN: case SDLK_s: down(); break;
            case SDLK_RETURN: case SDLK_SPACE: confirm(); break;
            case SDLK_x: case SDLK_b: if(mine.phase==PLAY) mine_dynamite(&mine); else back(); break;
            case SDLK_ESCAPE: case SDLK_p: back(); break;
            case SDLK_q: running=0; break;
            default: break;
            }
            if(e.type==SDL_JOYDEVICEADDED && !joy) joy=SDL_JoystickOpen(e.jdevice.which);
            if(e.type==SDL_JOYDEVICEREMOVED && joy && e.jdevice.which==SDL_JoystickInstanceID(joy)) {
                SDL_JoystickClose(joy); joy=NULL;
            }
            if(!joy) continue;
            SDL_JoystickID id=SDL_JoystickInstanceID(joy);
            if(e.type==SDL_JOYAXISMOTION && e.jaxis.which==id && e.jaxis.axis==1) axis(e.jaxis.value);
            if(e.type==SDL_JOYHATMOTION && e.jhat.which==id) {
                if(e.jhat.value & SDL_HAT_UP) move_menu(-1);
                else if(e.jhat.value & SDL_HAT_DOWN) down();
            }
            if(e.type==SDL_JOYBUTTONDOWN && e.jbutton.which==id) {
                /* Unified mapping: A / START confirm, B / SELECT / MENU back.
                   START pauses during play, B uses dynamite only during play. */
                if(e.jbutton.button==BM_BTN_START && mine.phase==PLAY) { mine_pause(&mine); selected=0; }
                else if(e.jbutton.button==BM_BTN_A || e.jbutton.button==BM_BTN_START) confirm();
                else if(e.jbutton.button==BM_BTN_B && mine.phase==PLAY) mine_dynamite(&mine);
                else if(e.jbutton.button==BM_BTN_B || e.jbutton.button==BM_BTN_SELECT ||
                        e.jbutton.button==BM_BTN_MENU) back();
            }
        }
        Uint32 now=SDL_GetTicks(); float dt=(float)(Uint32)(now-last)/1000.0f; last=now;
        if(dt>0.1f) dt=0.1f;
        Phase before=mine.phase; mine_update(&mine,dt);
        if(mine.phase!=before) selected=0;
        audio_reel(mine.phase==PLAY && mine.hook==RETRACT);
        events(); menu_draw();
        if(smoke && ++frames>=8) running=0;
        SDL_Delay(8);
    }
    if(joy) SDL_JoystickClose(joy);
    audio_close(); visual_close(); SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
