#pragma once

#include <config/parser.h>

static void next(int *i, int *l, int *c, char ch) {
  if (ch == '\n') {
    (*l)++;
    *c = 1;
  } else
    (*c)++;

  (*i)++;
}

uint8_t options(const char *code, char **project, char **folder, struct ConfigDefine **defines, size_t *defines_len, size_t *defines_cap, struct Args *args, int *index, int *line, int *col, int start, struct Arena *arena);
