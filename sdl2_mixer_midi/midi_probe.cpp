// SDL2_mixer MIDI playback in plain C++. argv[1]: last step (1 open audio, 2 load, 3 play, default 3)
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
extern "C" {
int SDL_Init(unsigned); void SDL_Quit(void); const char *SDL_GetError(void); const char *SDL_GetCurrentAudioDriver(void);
int Mix_OpenAudio(int, unsigned short, int, int); void *Mix_LoadMUS(const char *); int Mix_PlayMusic(void *, int);
int Mix_PlayingMusic(void); void Mix_HaltMusic(void); void Mix_FreeMusic(void *); void Mix_CloseAudio(void);
}
#define SAY(...) do { printf(__VA_ARGS__); printf("\n"); fflush(stdout); sync(); } while (0)
int main(int argc, char **argv) {
  int last = argc > 1 ? atoi(argv[1]) : 3;
  static const unsigned char smf[] = {'M','T','h','d',0,0,0,6,0,0,0,1,0,96, 'M','T','r','k',0,0,0,28,
    0,0x90,60,90, 96,0x80,60,0, 0,0x90,64,90, 96,0x80,64,0, 0,0x90,67,90, 96,0x80,67,0, 0,0xff,0x2f,0};
  FILE *f = fopen("/tmp/t.mid", "wb"); fwrite(smf, 1, sizeof(smf), f); fclose(f);
  alarm(25);
  SAY("init %d", SDL_Init(0x10));
  SAY("open %d, driver %s", Mix_OpenAudio(44100, 0x8010, 2, 1024), SDL_GetCurrentAudioDriver()); sleep(3);
  if (last >= 2) {
    SAY("loading");
    void *m = Mix_LoadMUS("/tmp/t.mid");
    SAY("loaded %p %s", m, m ? "" : SDL_GetError()); sleep(3);
    if (last >= 3 && m) {
      SAY("playing"); SAY("play %d", Mix_PlayMusic(m, -1));
      for (int i = 0; i < 12; i++) { sleep(1); SAY("alive %d playing %d", i, Mix_PlayingMusic()); }
      Mix_HaltMusic(); SAY("halted");
    }
    if (m) Mix_FreeMusic(m);
  }
  Mix_CloseAudio(); SDL_Quit(); SAY("done");
}
