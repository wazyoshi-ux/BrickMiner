#ifndef GOLD_AUDIO_H
#define GOLD_AUDIO_H
typedef enum { S_SHOT, S_GRAB, S_CASH, S_BLAST, S_ROUND, S_LOST, S_BUY, S_DENIED } Sound;
void audio_init(void);
void audio_settings(int effects,int music);
void audio_play(Sound sound);
void audio_close(void);
#endif
