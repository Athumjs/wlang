#include <utils/modules.h>
#include <utils/args.h>
#include <utils/error.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #include <io.h>
  #define F_OK 0
  #define access _access
  #define popen _popen
  #define pclose _pclose
  #define PATH_SEP '\\'
#else
  #include <dirent.h>
  #include <unistd.h>
  #include <libgen.h>
  #define PATH_SEP '/'
#endif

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

char *create_temp_dir() {
#ifdef _WIN32
  char temp_base[MAX_PATH];
  GetTempPathA(MAX_PATH, temp_base);
  char *dir = malloc(MAX_PATH);
  snprintf(dir, MAX_PATH, "%swl-XXXXXX", temp_base);
  if (_mktemp_s(dir, MAX_PATH) != 0) return NULL;
  _mkdir(dir);
  return dir;
#else
  char *dir = malloc(strlen("/tmp/wl-XXXXXX") + 1);
  strcpy(dir, "/tmp/wl-XXXXXX");
  if (mkdtemp(dir) == NULL) return NULL;
  return dir;
#endif
}

void copy_file(const char *src, const char *dst) {
  FILE *in = fopen(src, "rb");
  if (!in) return;
  FILE *out = fopen(dst, "wb");
  if (!out) {
    fclose(in);
    return;
  }

  char buffer[8192];
  size_t size;
  while ((size = fread(buffer, 1, sizeof(buffer), in)) > 0)
    fwrite(buffer, 1, size, out);
  fclose(in);
  fclose(out);
}

void remove_tmp_dir(const char *dir) {
  if (!dir) return;
  char filepath[1024];

#ifdef _WIN32
  char search_path[1024];
  snprintf(search_path, sizeof(search_path), "%s\\*", dir);

  WIN32_FIND_DATAA fd;
  HANDLE hFind = FindFirstFileA(search_path, &fd);
  if (hFind != INVALID_HANDLE_VALUE) {
    do {
      if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
      snprintf(filepath, sizeof(filepath), "%s\\%s", dir, fd.cFileName);
      remove(filepath); // Função padrão ISO C!
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
  }
  _rmdir(dir);
#else
  DIR *d = opendir(dir);
  if (d) {
    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
      if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
      snprintf(filepath, sizeof(filepath), "%s/%s", dir, entry->d_name);
      remove(filepath);
    }
    closedir(d);
  }
  rmdir(dir);
#endif
}

void find_gcc_file(const char *filename, char *buffer, size_t size) {
  char command[512];
#ifdef _WIN32
  snprintf(command, 512, "gcc --print-file-name=%s", filename);
#else
  snprintf(command, 512, "cc --print-file-name=%s", filename);
#endif
  FILE *file = popen(command, "r");
  if (file && fgets(buffer, size, file))
    buffer[strcspn(buffer, "\n")] = '\0';
  if (file) pclose(file);
}

char *get_runtime_path(uint8_t use_libc) {
  char *path = malloc(2048);

#ifndef _WIN32
  if (use_libc) {
    char crt1[512], crti[512];
    find_gcc_file("crt1.o", crt1, 512);
    find_gcc_file("crti.o", crti, 512);
    snprintf(path, 2048, "%s %s", crt1, crti);
    return path;
  }
#endif

  char exe_dir[PATH_MAX];

  if (get_exe_dir(exe_dir, sizeof(exe_dir))) {
    snprintf(path, 2048, "%s%crtw.o", exe_dir, PATH_SEP);
    if (access(path, F_OK) == 0)
      return path;
    snprintf(path, 2048, "%s%c..%clib%cwlang%crtw.o", exe_dir, PATH_SEP, PATH_SEP, PATH_SEP, PATH_SEP);
    if (access(path, F_OK) == 0)
      return path;
  }

  snprintf(path, 2048, "./build/rtw.o");
  return path;
}

int main(int argc, char **argv) {
  struct Arena arena;
  arena.current = arenaBlock_create(4096);
  struct Args *args = resolveArgs(argc, argv, &arena);

  struct Module modules = {
      .exports = hashmap_new(&arena, 8),
      .objs = malloc(sizeof(char *)),
      .objs_cap = 1,
      .objs_len = 0,
      .folder_name = create_temp_dir(),
      .args = args
  };

  load_module(&modules, &arena, args->input_file, 1, !args->no_entry);

  if (args->only_asm) {
    for (int i = 0; i < modules.objs_len; i++) {
      char src[PATH_MAX];
      snprintf(src, sizeof(src), "%s%c%s", modules.folder_name, PATH_SEP, modules.objs[i]);
      copy_file(src, modules.objs[i]);
      free(modules.objs[i]);
    }
  } else {
    if (args->only_obj) {
      for (int i = 0; i < modules.objs_len; i++) {
        char *filename = strrchr(modules.objs[i], '/');
        if (!filename) filename = strrchr(modules.objs[i], '\\');
        filename = filename ? filename + 1 : modules.objs[i];
        copy_file(modules.objs[i], filename);
        free(modules.objs[i]);
      }
    } else {
      char *path = NULL;
      if (!args->no_runtime)
        path = get_runtime_path(args->use_libc);

      char libc_end[2048] = "";
#ifdef _WIN32
      char exe_dir[PATH_MAX] = ".";
      get_exe_dir(exe_dir, sizeof(exe_dir));
      char kernel32[PATH_MAX];
      find_gcc_file("libkernel32.a", kernel32, sizeof(kernel32));

      if (args->use_libc) {
        char msvcrt[PATH_MAX];
        find_gcc_file("libmsvcrt.a", msvcrt, sizeof(msvcrt));
        snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\" \"%s\"", exe_dir, exe_dir, msvcrt, kernel32);
      }

      else if (!args->no_runtime)
        snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\"", exe_dir, exe_dir, kernel32);
#else
      if (args->use_libc) {
        if (args->no_runtime) {
          snprintf(libc_end, sizeof(libc_end), "-lc --dynamic-linker /usr/lib/ld-linux-x86-64.so.2");
        } else {
          char crtn[512];
          find_gcc_file("crtn.o", crtn, 512);
          snprintf(libc_end, sizeof(libc_end), "-lc %s --dynamic-linker /usr/lib/ld-linux-x86-64.so.2", crtn);
        }
      }
#endif

      const char *rt_str = path ? path : "";
      int len = strlen("ld -s -o ") + strlen(rt_str) + strlen(args->output_file) + strlen(libc_end) + 16;
      for (int i = 0; i < modules.objs_len; i++)
        len += strlen(modules.objs[i]) + 3;

      for (int i = 0; i < args->obj_files_len; i++)
        len += strlen(args->obj_files[i]) + 1;

      for (int i = 0; i < args->libs_path_len; i++)
        len += strlen(args->libs_path[i]) + 3;

      for (int i = 0; i < args->libs_len; i++)
        len += strlen(args->libs[i]) + 3;

      char *command = malloc(len);
#ifdef _WIN32
      if (path)
        snprintf(command, len, "ld -s -o \"%s\" \"%s\" ", args->output_file, rt_str);
      else snprintf(command, len, "ld -s -o \"%s\" ", args->output_file);
#else
      snprintf(command, len, "ld -s -o %s %s ", args->output_file, rt_str);
#endif

      for (int i = 0; i < modules.objs_len; i++) {
        strcat(command, "\"");
        strcat(command, modules.objs[i]);
        strcat(command, "\" ");
        free(modules.objs[i]);
      }

      for (int i = 0; i < args->obj_files_len; i++) {
        strcat(command, args->obj_files[i]);
        strcat(command, " ");
      }

      for (int i = 0; i < args->libs_path_len; i++) {
        strcat(command, "-L");
        strcat(command, args->libs_path[i]);
        strcat(command, " ");
      }

      for (int i = 0; i < args->libs_len; i++) {
        strcat(command, "-l");
        strcat(command, args->libs[i]);
        strcat(command, " ");
      }

      strcat(command, libc_end);

#ifdef _WIN32
      char *win_cmd = malloc(strlen(command) + 4);
      sprintf(win_cmd, "\"%s\"", command);
      system(win_cmd);
      free(win_cmd);
#else
      system(command);
#endif

      free(command);
      if (path) free(path);
    } 
  }

  remove_tmp_dir(modules.folder_name);
  free(modules.objs);
  free(modules.folder_name);
  free(args->libs);
  free(args->libs_path);
  free(args->include_paths);
  arena_destroy(&arena);
  return 0;
}
