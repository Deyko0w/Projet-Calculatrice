extern int __libc_single_threaded;
int __libc_single_threaded = 0;

#if defined(__arm__) && defined(__gnu_linux__)

// Symboles générés automatiquement par l'éditeur de liens (ld)
extern void (*__init_array_start[])(int, char **, char **) __attribute__((weak));
extern void (*__init_array_end[])(int, char **, char **) __attribute__((weak));
extern void (*__fini_array_start[])(void) __attribute__((weak));
extern void (*__fini_array_end[])(void) __attribute__((weak));

void __libc_csu_init(int argc, char **argv, char **envp) {
  if (!__init_array_start || !__init_array_end) return;
  
  const unsigned count = __init_array_end - __init_array_start;
  for (unsigned i = 0; i < count; ++i) {
    if (__init_array_start[i]) {
      __init_array_start[i](argc, argv, envp);
    }
  }
}

void __libc_csu_fini(void) {
  if (!__fini_array_start || !__fini_array_end) return;
  
  const unsigned count = __fini_array_end - __fini_array_start;
  // Exécution en ordre inverse pour les destructeurs
  for (unsigned i = count; i > 0; --i) {
    if (__fini_array_start[i - 1]) {
      __fini_array_start[i - 1]();
    }
  }
}

#endif
