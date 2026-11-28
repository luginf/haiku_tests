// Which SDL2 libraries load, and which formats SDL2_mixer and SDL2_image accept.
#include <dlfcn.h>
#include <stdio.h>
typedef int (*init_fn)(int);
static void formats(const char *lib, const char *init, const char *const *names, const int *flags, int n) {
  void *h = dlopen(lib, RTLD_NOW);
  printf("%-26s %s\n", lib, h ? "ok" : dlerror());
  if (!h || !init) return;
  init_fn f = (init_fn) dlsym(h, init);
  for (int i = 0; i < n; i++) printf("    %-8s %s\n", names[i], (f(flags[i]) & flags[i]) ? "yes" : "NO");
}
int main() {
  static const char *const mix[] = {"FLAC", "MOD", "MP3", "OGG", "MID", "OPUS"};
  static const int mix_f[] = {0x1, 0x2, 0x8, 0x10, 0x20, 0x40};
  static const char *const img[] = {"JPG", "PNG", "TIF", "WEBP"};
  static const int img_f[] = {1, 2, 4, 8};
  formats("libSDL2-2.0.so.0", 0, 0, 0, 0);
  formats("libSDL2_ttf-2.0.so.0", 0, 0, 0, 0);
  formats("libSDL2_image-2.0.so.0", "IMG_Init", img, img_f, 4);
  formats("libSDL2_mixer-2.0.so.0", "Mix_Init", mix, mix_f, 6);
}
