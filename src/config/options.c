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
  if (code[*i] != '"')
    errorLang("wl-cfg", *l, *c, "expected string");

  next(i, l, c, code[*i]);
  int start = *i;
  while (code[*i] && code[*i] != '"') next(i, l, c, code[*i]);
  if (code[*i] != '"')
    errorLang("wl-cfg", *l, *c, "missing terminating string");

  char *str = malloc(*i - start + 1);
  sprintf(str, "%.*s", *i - start, code + start);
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
      .name = "CFG_PROJECT_NAME",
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
       .name = "CFG_PROJECT_VERSION",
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

  else {
    char *name = arena_alloc(arena, len + 5);
    sprintf(name, "CFG_%.*s", len, code + start);
    while (isspace(code[*index])) next(index, line, col, code[*index]);
    if (code[*index] != '=') return 0;
    next(index, line, col, code[*index]);
    char *value = read_string(code, index, line, col);
    if (*defines_len == *defines_cap) {
      size_t oldCap = *defines_cap;
      *defines_cap *= 2;
      struct ConfigDefine *temp = arena_alloc(arena, *defines_cap * sizeof(struct ConfigDefine));
      memcpy(temp, *defines, oldCap * sizeof(struct ConfigDefine));
      *defines = temp;
    }

    (*defines)[*defines_len] = (struct ConfigDefine){
       .name = name,
       .value = arena_alloc(arena, strlen(value) + 1)
    };
    strcpy((*defines)[*defines_len].value, value);
    (*defines_len)++;
    free(value);
  }

  return 1;
}
