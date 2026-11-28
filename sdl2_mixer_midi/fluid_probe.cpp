// libfluidsynth alone: create a synth, load a soundfont (argv[1]), delete it.
// Built twice by run.sh: as is, and linked with Haiku's libmidi.so (which SDL2_mixer
// links too) without calling anything in it.
#include <dlfcn.h>
#include <stdio.h>
#include <unistd.h>
#define SAY(...) do { printf(__VA_ARGS__); printf("\n"); fflush(stdout); sync(); } while (0)
int main(int argc, char **argv) {
  alarm(60);
  void *h = dlopen("libfluidsynth.so.2", RTLD_NOW);
  if (!h) { SAY("dlopen: %s", dlerror()); return 1; }
  void *(*settings_new)() = (void *(*)()) dlsym(h, "new_fluid_settings");
  void *(*synth_new)(void *) = (void *(*)(void *)) dlsym(h, "new_fluid_synth");
  int (*sfload)(void *, const char *, int) = (int (*)(void *, const char *, int)) dlsym(h, "fluid_synth_sfload");
  void (*synth_delete)(void *) = (void (*)(void *)) dlsym(h, "delete_fluid_synth");
  void (*settings_delete)(void *) = (void (*)(void *)) dlsym(h, "delete_fluid_settings");
  SAY("new_fluid_settings");
  void *st = settings_new();
  SAY("new_fluid_synth");
  void *sy = synth_new(st);
  SAY("synth %s", sy ? "ok" : "NULL");
  if (sy && argc > 1) SAY("sfload: %d (-1 is a failure)", sfload(sy, argv[1], 1));
  if (sy) synth_delete(sy);
  settings_delete(st);
  SAY("done");
}
