
#include <stdlib.h>
#include <stdio.h>


#include "gba.h"
#include "mode0.h"
#include "sprites.h"
#include "play.h"
#include "digitalSound.h"


#include "temp.h"


SONG songs[10];
int intensity[10];
int paused;
int minute;
int second;
int frame;
int progress;

int currentSong = 0;


void initSongs(void)
{
    songs[0].sampleRate = temp_sampleRate;
    songs[0].length = temp_length;
    songs[0].data = temp_data;

    playSong(currentSong);
}



void playSong(int s) {
   
    playSoundA(songs[s].data, songs[s].length, soundA.looping);
  
    REG_TM2D = 65536 - 16384;
    REG_TM2CNT = TIMER_OFF;
    REG_TM3D = 65536 - 60;
    REG_TM3CNT = TIMER_OFF;
 

    

}

void prevSong() {
    currentSong =  (currentSong - 1 + SONGCOUNT) % SONGCOUNT;
    playSong(currentSong);

}

void nextSong() {
    currentSong = (currentSong + 1) % SONGCOUNT;
    playSong(currentSong);

}

   