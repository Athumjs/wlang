#pragma once

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #include <io.h>
  #define F_OK 0
  #define access _access
  #define popen _popen
  #define pclose _pclose
  #define realpath _realpath
  #define PATH_SEP '\\'
#else
  #include <dirent.h>
  #include <unistd.h>
  #include <libgen.h>
  #include <sys/stat.h>
  #define PATH_SEP '/'
#endif

int get_exe_dir(char *buffer, size_t size);
char *get_realpath(const char *path, char *resolved_buf);
