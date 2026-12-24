#ifndef GOLD_AUDIO_H
#define GOLD_AUDIO_H
typedef enum { S_SHOT, S_GRAB, S_CASH, S_BLAST, S_ROUND, S_LOST, S_BUY, S_DENIED, S_REEL } Sound;
void audio_init(void);
void audio_settings(int effects,int music);
void audio_play(Sound sound);
void audio_reel(int active);
void audio_close(void);
#endif
