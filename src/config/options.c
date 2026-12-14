#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <utils/error.h>
#include <utils/helpers.h>
#include <ctype.h>
#include <string.h>

char *create_dir(const char *dir_name) {
  char *dir = malloc(strlen(dir_name) + 1);
  strcpy(dir, dir_name);
#ifdef _WIN32
  _mkdir(dir);
  return dir;
#else
  mkdir(dir, 0755);
  return dir;
#endif
}

char *read_string(const char *code, int *i, int *l, int *c) {
  while (isspace(code[*i])) next(i, l, c, code[*i]);
  uint8_t is_str = 0;

  if (code[*i] == '"') {
    next(i, l, c, code[*i]);
    is_str = 1;
  }

  int start = *i;
  while (code[*i] && code[*i] != '"' && (is_str || (!isspace(code[*i]) && code[*i] != ','))) next(i, l, c, code[*i]);
  if (is_str && code[*i] != '"')
      errorLang("wl-cfg", *l, *c, "missing terminating string");
  char *str = malloc(*i - start + 1);
  sprintf(str, "%.*s", *i - start, code + start);
  if (is_str)
    next(i, l, c, code[*i]);
  return str;
}

uint8_t options(const char *code, char **project, char **folder, struct ConfigDefine **defines, size_t *defines_len, size_t *defines_cap, struct Args *args, int *index, int *line, int *col, int start, struct Arena *arena) {
  int len = *index - start; 

  if (len == 4 && memcmp(code + start, "name", 4) == 0) {
    if (*project != NULL)
      errorLang("wl-cfg", *line, *col, "project-name already defined");

    *project = read_string(code, index, line, col);

    if (*defines_len == *defines_cap) {
      size_t oldCap = *defines_cap;
      *defines_cap *= 2;
      struct ConfigDefine *temp = arena_alloc(arena, *defines_cap * sizeof(struct ConfigDefine));
      memcpy(temp, *defines, oldCap * sizeof(struct ConfigDefine));
      *defines = temp;
    }

    (*defines)[*defines_len] = (struct ConfigDefine){
      .name = "_CFG_PROJECT_NAME",
      .value = arena_alloc(arena, strlen(*project) + 1)
    };
    strcpy((*defines)[*defines_len].value, *project);
    (*defines_len)++;
  }

  else if (len == 7 && memcmp(code + start, "version", 7) == 0) {
    char *version = read_string(code, index, line, col);

    if (*defines_len == *defines_cap) {
      size_t oldCap = *defines_cap;
      *defines_cap *= 2;
      struct ConfigDefine *temp = arena_alloc(arena, *defines_cap * sizeof(struct ConfigDefine));
      memcpy(temp, *defines, oldCap * sizeof(struct ConfigDefine));
      *defines = temp;
    }

    (*defines)[*defines_len] = (struct ConfigDefine){
       .name = "_CFG_PROJECT_VERSION",
       .value = arena_alloc(arena, strlen(version) + 1)
    };
    strcpy((*defines)[*defines_len].value, version);
    (*defines_len)++;
    free(version);
  }

  else if (len == 3 && memcmp(code + start, "dir", 3) == 0) {
    if (*folder != NULL)
      errorLang("wl-cfg", *line, *col, "project-dir already defined");

    char *dir_name = read_string(code, index, line, col);
    *folder = create_dir(dir_name);
    free(dir_name);
  }

  else if (len == 5 && memcmp(code + start, "entry", 5) == 0) {
    char *str = read_string(code, index, line, col);
    args->input_file = arena_alloc(arena, strlen(str) + 1);
    strcpy(args->input_file, str);
    free(str);
  }

  else if (len == 6 && memcmp(code + start, "define", 6) == 0) {
    char *name = read_string(code, index, line, col);
    char *value = read_string(code, index, line, col);

    if (*defines_len == *defines_cap) {
      size_t oldCap = *defines_cap;
      *defines_cap *= 2;
      struct ConfigDefine *temp = arena_alloc(arena, *defines_cap * sizeof(struct ConfigDefine));
      memcpy(temp, *defines, oldCap * sizeof(struct ConfigDefine));
      *defines = temp;
    }

    (*defines)[*defines_len] = (struct ConfigDefine){
       .name = arena_alloc(arena, strlen(name) + 14),
       .value = arena_alloc(arena, strlen(value) + 1)
    };
    sprintf((*defines)[*defines_len].name, "_CFG_PROJECT_%s", name);
    strcpy((*defines)[*defines_len].value, value);
    (*defines_len)++;
    free(name);
    free(value);
  }

  else if (len == 4 && memcmp(code + start, "libs", 4) == 0) {
    char *str = read_string(code, index, line, col);

    if (strcmp(str, "c") == 0) {
      free(str);
      args->use_libc = 1;
      while (isspace(code[*index])) next(index, line, col, code[*index]);
      if (code[*index] != ',') return 1;
      next(index, line, col, code[*index]);
      str = read_string(code, index, line, col);
    }

    char **libs = malloc(sizeof(char *));
    size_t libs_cap = 1;
    size_t libs_len = 1;
    libs[0] = arena_alloc(arena, strlen(str) + 1);
    strcpy(libs[0], str);
    free(str);

    while (code[*index] == ',') {
      next(index, line, col, code[*index]);
      str = read_string(code, index, line, col);

      if (strcmp(str, "c") == 0) {
        free(str);
        args->use_libc = 1;

        if (code[*index] != ',') {
          args->libs = libs;
          args->libs_len = libs_len;
          return 1;
        }

        next(index, line, col, code[*index]);
        str = read_string(code, index, line, col);
      }

      if (libs_len == libs_cap) {
        if (libs_cap == 0)
          libs_cap = 1;
        else libs_cap *= 2;
        libs = realloc(libs, libs_cap * sizeof(char *));
      }
      libs[libs_len] = arena_alloc(arena, strlen(str) + 1);
      strcpy(libs[libs_len], str);
      libs_len++;
      free(str);
      while (isspace(code[*index])) next(index, line, col, code[*index]);
    }

    args->libs = libs;
    args->libs_len = libs_len;
  }

  else if (len == 9 && memcmp(code + start, "lib-paths", 9) == 0) {
    char **lib_paths = malloc(sizeof(char *));
    size_t lib_paths_cap = 1;
    size_t lib_paths_len = 1;
    char *str = read_string(code, index, line, col);
    lib_paths[0] = arena_alloc(arena, strlen(str) + 1);
    strcpy(lib_paths[0], str);
    free(str);

    while (code[*index] == ',') {
      next(index, line, col, code[*index]);
      if (lib_paths_len == lib_paths_cap) {
        if (lib_paths_cap == 0)
          lib_paths_cap = 1;
        else lib_paths_cap *= 2;
        lib_paths = realloc(lib_paths, lib_paths_cap * sizeof(char *));
      }
      char *str = read_string(code, index, line, col);
      lib_paths[lib_paths_len] = arena_alloc(arena, strlen(str) + 1);
      strcpy(lib_paths[lib_paths_len], str);
      lib_paths_len++;
      free(str);
      while (isspace(code[*index])) next(index, line, col, code[*index]);
    }

    args->libs_path = lib_paths;
    args->libs_path_len = lib_paths_len;
  }

  else if (len == 13 && memcmp(code + start, "include-paths", 13) == 0) {
    char **include_paths = malloc(sizeof(char *));
    size_t include_paths_cap = 1;
    size_t include_paths_len = 1;
    char *str = read_string(code, index, line, col);
    include_paths[0] = arena_alloc(arena, strlen(str) + 1);
    strcpy(include_paths[0], str);
    free(str);

    while (code[*index] == ',') {
      next(index, line, col, code[*index]);
      if (include_paths_len == include_paths_cap) {
        if (include_paths_cap == 0)
          include_paths_cap = 1;
        else include_paths_cap *= 2;
        include_paths = realloc(include_paths, include_paths_cap * sizeof(char *));
      }
      char *str = read_string(code, index, line, col);
      include_paths[include_paths_len] = arena_alloc(arena, strlen(str) + 1);
      strcpy(include_paths[include_paths_len], str);
      include_paths_len++;
      free(str);
      while (isspace(code[*index])) next(index, line, col, code[*index]);
    }

    args->include_paths = include_paths;
    args->include_paths_len = include_paths_len;
  }

  else if (len == 10 && memcmp(code + start, "no-runtime", 10) == 0) {
    args->no_runtime = 1;
    args->no_entry = 1;
  }
  
  else if (len == 8 && memcmp(code + start, "no-entry", 8) == 0)
    args->no_entry = 1;

  else return 0;
  return 1;
}
