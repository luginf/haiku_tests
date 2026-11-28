// Control test: SDL2_mixer playing a WAV file (one second of a square wave), no MIDI.
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
extern "C" {
int SDL_Init(unsigned); void SDL_Quit(void); const char *SDL_GetError(void);
int Mix_OpenAudio(int, unsigned short, int, int); void *Mix_LoadMUS(const char *); int Mix_PlayMusic(void *, int);
int Mix_PlayingMusic(void); void Mix_FreeMusic(void *); void Mix_CloseAudio(void);
}
#define SAY(...) do { printf(__VA_ARGS__); printf("\n"); fflush(stdout); sync(); } while (0)
static void put(FILE *f, uint32_t v, int n) { while (n--) { fputc(v & 255, f); v >>= 8; } }
int main() {
  FILE *f = fopen("/tmp/probe.wav", "wb");
  const int rate = 22050;
  fputs("RIFF", f); put(f, 36 + rate * 2, 4); fputs("WAVEfmt ", f); put(f, 16, 4); put(f, 1, 2); put(f, 1, 2);
  put(f, rate, 4); put(f, rate * 2, 4); put(f, 2, 2); put(f, 16, 2); fputs("data", f); put(f, rate * 2, 4);
  for (int i = 0; i < rate; i++) put(f, (i / 25) & 1 ? 3000 : (uint16_t) -3000, 2);
  fclose(f);
  alarm(25);
  SAY("init %d", SDL_Init(0x10));
  SAY("open %d", Mix_OpenAudio(44100, 0x8010, 2, 1024));
  void *m = Mix_LoadMUS("/tmp/probe.wav");
  SAY("loaded %s", m ? "ok" : SDL_GetError());
  if (!m) return 1;
  SAY("play %d", Mix_PlayMusic(m, -1));
  sleep(12);
  SAY("playing %d", Mix_PlayingMusic());
  Mix_FreeMusic(m); Mix_CloseAudio(); SDL_Quit(); SAY("done");
}
