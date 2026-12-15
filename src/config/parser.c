#include "config.h"
#include <stdlib.h>
#include <utils/error.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <utils/helpers.h>

#define NEXT() next(&index, &line, &col, code[index])

void config_parser(struct Args *args, struct Arena *arena) {
  FILE *file = fopen("wl-cfg", "rb");
  if (file == NULL) errorGeneric("'wl-cfg' configuration file not found");

  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);

  char *code = arena_alloc(arena, size + 1);
  size_t bytes = fread(code, 1, size, file);
  code[bytes] = '\0';
  fclose(file);

  int index = 0;
  int line = 1;
  int col = 1;
  char *folder = NULL;
  char *project = NULL;

  struct ConfigDefine *defines = arena_alloc(arena, sizeof(struct ConfigDefine));
  size_t defines_cap = 1;
  size_t defines_len = 0;

  while (index < bytes) {
    char ch = code[index];

    if (ch == ';') {
      while (code[index] && code[index] != '\n') NEXT();
      continue;
    }

    if (isalpha(ch)) {
      int start = index;
      while (code[index] && !isspace(code[index])) NEXT();
      if (options(code, &project, &folder, &defines, &defines_len, &defines_cap, args, &index, &line, &col, start, arena)) continue;
      char *option = arena_alloc(arena, index - start + 1);
      memcpy(option, code + start, index - start);
      option[index - start] = '\0';
      errorLang("wl-cfg", line, col - (index - start), "invalid option '%s'", option);
    }

    if (isspace(ch)) {
      NEXT();
      continue;
    }

    errorLang("wl-cfg", line, col, "invalid character '%c'", ch);
  }

  args->defines = defines;
  args->defines_len = defines_len;

  if (args->input_file == NULL)
    errorGeneric("the configuration file 'wl-cfg' did not find 'entry'");

  if (project == NULL) {
    if (folder != NULL) {
      args->output_file = arena_alloc(arena, strlen(folder) + 7);
#ifdef _WIN32
      sprintf(args->output_file, "%s%c%s", folder, PATH_SEP, "a.exe");
#else
      sprintf(args->output_file, "%s%c%s", folder, PATH_SEP, "a.out");
#endif
      free(folder);
    } else {
#ifdef _WIN32
      args->output_file = "a.exe";
#else
      args->output_file = "a.out";
#endif
    }

    return;
  }

  if (folder != NULL) {
#ifdef _WIN32
    args->output_file = arena_alloc(arena, strlen(folder) + strlen(project) + 6);
    sprintf(args->output_file, "%s%c%s.exe", folder, PATH_SEP, project);
    free(folder);
#else
    args->output_file = arena_alloc(arena, strlen(folder) + strlen(project) + 2);
    sprintf(args->output_file, "%s%c%s", folder, PATH_SEP, project);
    free(folder);
#endif
  } else {
#ifdef _WIN32
    args->output_file = arena_alloc(arena, strlen(project) + 5);
    sprintf(args->output_file, "%s.exe", project);
#else
    args->output_file = arena_alloc(arena, strlen(project) + 1);
    sprintf(args->output_file, "%s", project);
#endif
  }

  free(project);
}
