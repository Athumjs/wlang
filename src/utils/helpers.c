#include <stdlib.h>
#include <string.h>
#include <utils/helpers.h>

int get_exe_dir(char *buffer, size_t size) {
#ifdef _WIN32
  DWORD len = GetModuleFileNameA(NULL, buffer, (DWORD)size);
  if (len == 0 || len >= size) return 0;
  char *last_slash = strrchr(buffer, '\\');
  if (!last_slash) last_slash = strrchr(buffer, '/');
  if (last_slash) *last_slash = '\0';
  return 1;
#else
  ssize_t len = readlink("/proc/self/exe", buffer, size - 1);
  if (len == -1) return 0;
  buffer[len] = '\0';
  char *last_slash = strrchr(buffer, '/');
  if (last_slash) *last_slash = '\0';
  return 1;
#endif
}

char *get_realpath(const char *path, char *resolved_buf) {
#ifdef _WIN32
  if (realpath(resolved_buf, path, PATH_MAX) == NULL) return NULL;
  if (access(resolved_buf, F_OK) != 0) return NULL;
  return resolved_buf;
#else
  return realpath(path, resolved_buf);
#endif
}
