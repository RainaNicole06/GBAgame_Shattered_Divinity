#ifndef PLAY_H
#define PLAY_H

#define SONGCOUNT 10

typedef struct {
    unsigned int sampleRate;
    unsigned int length;
    signed char* data;

} SONG;

extern SONG songs[SONGCOUNT];

void init();
void update();
void draw();

void playSong(int song);
void prevSong();
void nextSong();
void initSongs();

extern int paused;
extern int shuffle;
extern int currentSong;

extern int minute;
extern int second;


#endif