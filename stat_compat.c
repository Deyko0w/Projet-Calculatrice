// stat_compat.c
#include <sys/stat.h>

#if defined(TARGET_ARM) && defined(HOST_MACOS)

#define _STAT_VER_LINUX 3

extern int __fxstat(int ver, int fd, struct stat *buf);
extern int __xstat(int ver, const char *path, struct stat *buf);
extern int __fxstat64(int ver, int fd, struct stat64 *buf);
extern int __xstat64(int ver, const char *path, struct stat64 *buf);

int stat(const char *path, struct stat *buf) {
  return __xstat(_STAT_VER_LINUX, path, buf);
}
int fstat(int fd, struct stat *buf) {
  return __fxstat(_STAT_VER_LINUX, fd, buf);
}
int stat64(const char *path, struct stat64 *buf) {
  return __xstat64(_STAT_VER_LINUX, path, buf);
}
int fstat64(int fd, struct stat64 *buf) {
  return __fxstat64(_STAT_VER_LINUX, fd, buf);
}

#endif
