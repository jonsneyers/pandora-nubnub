#include "sound.h"

Sound::Sound() {
    opened=false;
    #ifdef __EMSCRIPTEN__
    // the browser mixes on the main thread: a bigger buffer avoids crackling on phones
    if (Mix_OpenAudio(44100,MIX_DEFAULT_FORMAT,2,8192)<0) {
#else
    if (Mix_OpenAudio(44100,MIX_DEFAULT_FORMAT,2,4096)<0) {
#endif
	    printf("Could not open audio\n");
	    return;
	    //throw Exiter("Could not open audio");
    } else {
	printf("Audio opened.\n");
    }
    opened=true;

/*    int j;
    const int total = Mix_GetNumChunkDecoders();
    for (j = 0; j < total; j++)
       printf("Supported chunk decoder: [%s]\n", Mix_GetChunkDecoder(j));

    const int totalm = Mix_GetNumMusicDecoders();
    for (j = 0; j < totalm; j++)
       printf("Supported music decoder: [%s]\n", Mix_GetMusicDecoder(j));
*/
    Mix_AllocateChannels(8);
    printf("Audio channels allocated.\n");
//    Mix_ReserveChannels(1);
//    printf("Speech channel reserved.\n");
    music = Mix_LoadMUS(MENUMUSIC);
    music_next = NULL;
    Mix_Volume(-1,100);
    Mix_Volume(0,100);
    Mix_VolumeMusic(100);
    musicvol=100;
    fxvol=100;
//    if (!music) throw Exiter("Could not load music");
//    else {
    if (music) {
	printf("Background music loaded.\n");
	Mix_FadeInMusic(music, -1, 1000);
    }
	
    for (int i=0; i < NB_SOUNDS; i++) {
	    sounds[i] = NULL;
	    loopchan[i] = -1;
	    loopdecay[i] = 0;
    }
	
    speech = NULL;
    speechvol = 100;
    speakthread = NULL;
    speakprepare = false;
    soundpath[0]=0;
    printf("Loading sound effects.\n");
    loadsounds("sound/");
    printf("Sound effects loaded.\n");
}

void Sound::mute() {
    mute_sound();
    mute_music();
}
void Sound::mute_sound() {
    for (int i=0; i < NB_SOUNDS; i++) {
	if (loopchan[i] != -1) {
	    Mix_FadeOutChannel(loopchan[i],200);
	    loopchan[i] = -1;
	}
    }
}
void Sound::mute_music() {
    Mix_PauseMusic();
//	Mix_VolumeMusic(0);
}
void Sound::unmute() {
    Mix_Volume(-1,fxvol);
    Mix_Volume(0,speechvol);
    Mix_ResumeMusic();
//	Mix_VolumeMusic(musicvol);
}

void Sound::volume(int musicv, int fx, int speechv) {
	Mix_Volume(-1,fx);
	Mix_Volume(0,speechv);
	Mix_VolumeMusic(musicv);
	if (musicvol==0 && musicv>0) {
	    musicvol=musicv;
	    playmusic(MENUMUSIC);
	}
	if (musicv==0 && musicvol>0 && music) {
	    Mix_FadeOutMusic(1000);
	    Mix_FreeMusic(music);
	    music = NULL;
	}
	speechvol = speechv;
	musicvol = musicv;
	fxvol = fx;
}
void Sound::freesounds() {
	for (int i=0; i < NB_SOUNDS; i++)
		if(sounds[i]) Mix_FreeChunk(sounds[i]);
}

void Sound::loadsounds(const char* filename) {
	if (!strcmp(soundpath,filename)) return; // already loaded
	char f[300];
	freesounds();
	strcpy(f,filename); strcat(f,"grow.ogg");
	sounds[0] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"hurt.ogg");
	sounds[1] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"levelup.ogg");
	sounds[2] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"size_up.ogg");
	sounds[3] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"size_down.ogg");
	sounds[4] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"suck.ogg");
	sounds[5] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"full.ogg");
	sounds[6] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"bonus.ogg");
	sounds[7] = Mix_LoadWAV(f);
	strcpy(f,filename); strcat(f,"beep.ogg");
	sounds[8] = Mix_LoadWAV(f);
	for (int i=0; i<9; i++)
	    if (!sounds[i]) throw Exiter("Could not load sound");

	printf("Sounds loaded\n");

/*
    for (int i=0; i<255; i+=3) {
	Mix_SetPanning(MIX_CHANNEL_POST,254-i,i);
	SDL_Delay(100);
    }
    */
	strcpy(soundpath,filename);
}

void Sound::playsound(int nb) {
    playsound(nb,127);
}
// pos=0 : left; pos = 254 : right
void Sound::playsound(int nb, int pos) {
    if (sounds[nb] && fxvol>0) {
//	printf("Playing sound at pos %i\n",pos);
	int c = Mix_GroupAvailable(-1);
//	if (c == -1) throw Exiter("Couldn't play sound");
	if (c == -1) return;
//	if (!Mix_SetPanning(c, (254-pos)*fxvol/128, pos*fxvol/128)) throw Exiter("Couldn't set panning");
	if (!Mix_SetPanning(c, (254-pos), pos)) throw Exiter("Couldn't set panning");
	c = Mix_PlayChannel(c, sounds[nb], 0);
    }
}
int Sound::loopsound(int nb, int pos) {
    if (sounds[nb] && fxvol>0) {
	int c = Mix_GroupAvailable(-1);
	if (c == -1) return -1;
	if (c == -1) throw Exiter("Couldn't play sound");
	if (!Mix_SetPanning(c, 254-pos, pos)) throw Exiter("Couldn't set panning");
	c = Mix_PlayChannel(c, sounds[nb], -1);
	return c;
    } else printf("Not playing sound %i\n",nb);
    return -1;
}
void Sound::stoploopsound(int c) {
	Mix_FadeOutChannel(c,200);
}

void Sound::safeloopsound(int nb, int pos) {
    safeloopsound(nb,pos,255);
}
void Sound::safeloopsound(int nb, int pos, int vol) {
    loopdecay[nb]=4; // nb of frames to "bridge"
    if (loopchan[nb] < 0)
	loopchan[nb] = loopsound(nb,pos);
    if (!Mix_SetPanning(loopchan[nb], (254-pos)*vol/255, pos*vol/255)) //throw Exiter("Couldn't set panning");
	printf("Couldn't set panning at pos %i and vol %i\n",pos,vol);
}
void Sound::safestoploopsound(int nb) {
    if (loopchan[nb] != -1 && loopdecay[nb] < 0) {
	     stoploopsound(loopchan[nb]);
	     loopchan[nb] = -1;
    } else loopdecay[nb]--;
}
void Sound::stopmusic(int fadeout) {
    if (music) {
	Mix_FadeOutMusic(fadeout);
    }
}

void Sound::loadmusic(const char *filename) {
    if (music_next) {
      Mix_FreeMusic(music_next);
    }
    music_next = Mix_LoadMUS(filename);
    if (!music_next) throw Exiter("Could not load music");
}
void Sound::playloadedmusic(int fadein) {
    if (music) {
      Mix_FreeMusic(music);
    }
    if (!music_next) throw Exiter("No music preloaded");
    music = music_next;
    music_next = NULL;
    Mix_FadeInMusic(music, -1, fadein);
}
void Sound::playmusic(const char *filename, int fadein) {
    if (music) {
//    Mix_FadeOutMusic(10);
//    SDL_Delay(500);
      Mix_FreeMusic(music);
      music = NULL;
    }
    Mix_FadeOutChannel(-1,500);
    if (musicvol>0) {
//    printf("Loading music: %s\n",filename);
    music = Mix_LoadMUS(filename);
    if (!music) throw Exiter("Could not load music");
//    printf("Music loaded\n");
    Mix_FadeInMusic(music, -1, fadein);
    }
}
void Sound::playmusic(const char *filename) {
    playmusic(filename,2000);
}
int do_speak(void *sound) {
    Sound *s = (Sound *) sound;
    system(s->speechmsg);
    Mix_FreeChunk(s->speech);
    s->speech=Mix_LoadWAV("/tmp/microbes_tmp.wav");
    Mix_Volume(0,s->speechvol);
    Mix_PlayChannel(0, s->speech, 0);
    s->speakprepare=false;
    return 0;
}
void Sound::speak(const char *msg, const char *effects, const int pos) {
#ifdef __EMSCRIPTEN__
    return;
#endif
    if (speechvol==0) return;
    if (msg[0]==0) return;
    if (Mix_Playing(0)) {
	Mix_FadeOutChannel(0,100);
    }
    snprintf(speechmsg,250,"./speak -v%s -w /tmp/microbes_tmp.wav \"%s\"",effects,msg);
    if (speakthread) SDL_WaitThread(speakthread, NULL);
    speakprepare=true;
    if (pos != 127)
      Mix_SetPanning(0, (254-pos), pos);
    else
      Mix_SetPanning(0, 255, 255);
    speakthread = SDL_CreateThread(do_speak, "speak", this);
}
void Sound::speak(const char *msg, const char *effects) {
    speak(msg,effects,127);
}
void Sound::speak(const char *msg) {
    speak(msg,"en-sc");
}
bool Sound::speaking() {
    if (Mix_Playing(0)) return true;
    if (speakprepare) return true;
    return false;
}
void Sound::exit() {
    while (speakprepare) SDL_Delay(100);
	Mix_FadeOutMusic(1000);
        Mix_FadeOutChannel(-1,1000);
	if (music) Mix_FreeMusic(music);
	freesounds();
	if (speech) Mix_FreeChunk(speech);
	Mix_CloseAudio();
}