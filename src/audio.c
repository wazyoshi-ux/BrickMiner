#include "audio.h"
#include <SDL.h>
#include <stdio.h>
#include <string.h>
typedef struct { Uint8 *data; Uint32 bytes; } Clip;
typedef struct { int clip; Uint32 pos; } Voice;
static Clip clips[9];
static Voice voices[4];
static SDL_AudioDeviceID device;
static int effects_on=1,music_on=1,next_voice;
static const char *names[]={"shot","grab","cash","blast","round","lost","buy","denied","music"};
static void mix(void *unused,Uint8 *stream,int len) {
    (void)unused;
    memset(stream,0,(size_t)len);
    Sint16 *out=(Sint16 *)stream;
    for(int i=0;i<len/2;i++) {
        int value=0;
        if(music_on && clips[8].bytes) {
            static Uint32 pos;
            value=(int)((Sint16 *)clips[8].data)[pos/2]*55/100;
            pos+=2; if(pos>=clips[8].bytes) pos=0;
        }
        if(effects_on) for(int j=0;j<4;j++) {
            Voice *v=&voices[j];
            if(v->clip<0) continue;
            Clip *c=&clips[v->clip];
            if(v->pos+2>c->bytes) { v->clip=-1; continue; }
            value+=(int)((Sint16 *)c->data)[v->pos/2]*85/100; v->pos+=2;
        }
        if(value>32767) value=32767;
        if(value< -32768) value= -32768;
        out[i]=(Sint16)value;
    }
}
static void load_clip(int index) {
    char path[128]; SDL_AudioSpec src; Uint8 *data=NULL; Uint32 bytes=0;
    snprintf(path,sizeof(path),"assets/sounds/%s.wav",names[index]);
    if(!SDL_LoadWAV(path,&src,&data,&bytes)) {
        fprintf(stderr,"Audio %s: %s\n",path,SDL_GetError()); return;
    }
    SDL_AudioCVT cvt;
    if(SDL_BuildAudioCVT(&cvt,src.format,src.channels,src.freq,AUDIO_S16SYS,1,22050)<0) {
        SDL_FreeWAV(data); return;
    }
    cvt.len=(int)bytes; cvt.buf=SDL_malloc((size_t)bytes*(size_t)cvt.len_mult);
    if(!cvt.buf) { SDL_FreeWAV(data); return; }
    memcpy(cvt.buf,data,bytes); SDL_FreeWAV(data);
    if(SDL_ConvertAudio(&cvt)<0) { SDL_free(cvt.buf); return; }
    clips[index].data=cvt.buf; clips[index].bytes=(Uint32)cvt.len_cvt & ~1u;
}
void audio_init(void) {
    for(int i=0;i<4;i++) voices[i].clip=-1;
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0) return;
    SDL_AudioSpec want; SDL_zero(want);
    want.freq=22050; want.format=AUDIO_S16SYS; want.channels=1;
    want.samples=512; want.callback=mix;
    device=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
    if(!device) { fprintf(stderr,"Audio: %s\n",SDL_GetError()); return; }
    for(int i=0;i<9;i++) load_clip(i);
    SDL_PauseAudioDevice(device,0);
}
void audio_settings(int effects,int music) {
    if(device) SDL_LockAudioDevice(device);
    effects_on=!!effects; music_on=!!music;
    if(!effects_on) for(int i=0;i<4;i++) voices[i].clip=-1;
    if(device) SDL_UnlockAudioDevice(device);
}
void audio_play(Sound sound) {
    if(!device || sound<0 || sound>S_DENIED) return;
    SDL_LockAudioDevice(device);
    if(effects_on && clips[sound].bytes) {
        Voice *v=&voices[next_voice++ & 3]; next_voice &= 3;
        v->clip=sound; v->pos=0;
    }
    SDL_UnlockAudioDevice(device);
}
void audio_close(void) {
    if(device) { SDL_CloseAudioDevice(device); device=0; }
    for(int i=0;i<9;i++) { SDL_free(clips[i].data); clips[i].data=NULL; clips[i].bytes=0; }
}
