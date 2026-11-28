#ifndef SOUND_H
#define SOUND_H

#include "SDL.h"
#include "SDL_mixer.h"
#include "SDL_thread.h"
#include "util.h"

#define MENUMUSIC "music/bg_music_menu.mod"
#define LEVEL1MUSIC "music/bg_music1.mod"
#define LEVEL11MUSIC "music/bg_music11.mod"
#define LEVEL16MUSIC "music/bg_music16.mod"
#define LEVEL21MUSIC "music/bg_music21.mod"
#define LEVEL26MUSIC "music/bg_music26.mod"
#define LEVEL29MUSIC "music/bg_music29.mod"
#define LEVEL31MUSIC "music/bg_music31.mod"
#define BONUSMUSIC "music/bg_music_bonus.mod"
#define SLOWMUSIC "music/bg_music_slow.mod"
#define FASTMUSIC "music/bg_music_fast.mod"
#define SURVMUSIC "music/bg_music_surv.mod"
#define REPULMUSIC "music/bg_music_repul.mod"
#define NB_SOUNDS 10

class Sound {
public:
    Mix_Music *music;
    Mix_Music *music_next;
    Mix_Chunk *sounds[NB_SOUNDS];
    int loopchan[NB_SOUNDS];
    int loopdecay[NB_SOUNDS];
    Mix_Chunk *speech;
    char soundpath[80];
    char speechmsg[200];
    int speechvol, fxvol, musicvol;
    bool opened;
    Sound();
    void volume(int musicv, int fx, int speechv);
    void playmusic(const char *filename);
    void stopmusic(int fadeout);
    void playmusic(const char *filename, int fadein);

    void loadmusic(const char *filename);
    void playloadedmusic(int fadein);

    void mute();
    void mute_sound();
    void mute_music();
    void unmute();

    void speak(const char *msg);
    void speak(const char *msg,const char *effects);
    void speak(const char *msg,const char *effects, const int pos);
    void playsound(int nb);
    void playsound(int nb, int pos);
    int loopsound(int nb, int pos);
    void stoploopsound(int c);
    void safeloopsound(int nb, int pos, int vol);
    void safeloopsound(int nb, int pos);
    void safestoploopsound(int c);
    void loadsounds(const char *filename);
    void exit();
    bool speaking();
    bool speakprepare;
private:
    void freesounds();
    SDL_Thread *speakthread;
};


#endif