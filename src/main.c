#include <utils/modules.h>
#include <utils/args.h>
#include <utils/error.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <utils/helpers.h>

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

void find_cc_file(const char *filename, char *buffer, size_t size) {
  buffer[0] = '\0';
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
    find_cc_file("crt1.o", crt1, 512);
    find_cc_file("crti.o", crti, 512);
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

void find_dynamic_linker(char *buffer, size_t size) {
  buffer[0] = '\0';
  FILE *file = popen("cc -### -xc /dev/null 2>&1 | tr ' ' '\\n' | grep -A1 '^-dynamic-linker$' | tail -n1 | tr -d '\"'", "r");
  if (file && fgets(buffer, size, file))
    buffer[strcspn(buffer, " \t\r\n")] = '\0';
  if (file) pclose(file);
}

static char *global_tmp_dir = NULL;

void clean_tmp() {
  if (!global_tmp_dir) return;
  remove_tmp_dir(global_tmp_dir);
  free(global_tmp_dir);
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

  global_tmp_dir = modules.folder_name;
  atexit(clean_tmp);
  load_module(&modules, &arena, args->input_file, 1, !args->no_entry && !args->only_asm && !args->only_obj);

  if (args->only_asm) {
    copy_file(modules.objs[0], args->output_file);
    free(modules.objs[0]);
  } else {
    if (args->only_obj) {
      copy_file(modules.objs[0], args->output_file);
      free(modules.objs[0]);
    } else {
      char *path = NULL;
      if (!args->no_runtime)
        path = get_runtime_path(args->use_libc);

      char libc_end[2048] = "";
#ifdef _WIN32
      char exe_dir[PATH_MAX] = ".";
      get_exe_dir(exe_dir, sizeof(exe_dir));
      char kernel32[PATH_MAX];
      find_cc_file("libkernel32.a", kernel32, sizeof(kernel32));

      if (args->use_libc) {
        char msvcrt[PATH_MAX];
        find_cc_file("libmsvcrt.a", msvcrt, sizeof(msvcrt));
        snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\" \"%s\"", exe_dir, exe_dir, msvcrt, kernel32);
      }

      else if (!args->no_runtime)
        snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\"", exe_dir, exe_dir, kernel32);
#else
      if (args->use_libc) {
        char dyn_linker[512];
        find_dynamic_linker(dyn_linker, sizeof(dyn_linker));

        if (args->no_runtime) {
          snprintf(libc_end, sizeof(libc_end), "-lc --dynamic-linker %s", dyn_linker);
        } else {
          char crtn[512];
          find_cc_file("crtn.o", crtn, 512);
          snprintf(libc_end, sizeof(libc_end), "-lc %s --dynamic-linker %s", crtn, dyn_linker);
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
      int status = system(win_cmd);
      if (status != 0)
        errorGeneric("linker failed.");
      free(win_cmd);
#else
      int status = system(command);
      if (status != 0)
        errorGeneric("linker failed.");
#endif

      free(command);
      if (path) free(path);
    } 
  }

  free(modules.objs);
  free(args->libs);
  free(args->libs_path);
  free(args->include_paths);
  arena_destroy(&arena);
  return 0;
}
