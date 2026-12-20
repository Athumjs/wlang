#pragma once

#include <utils/hashmap.h>
#include <utils/arena.h>

struct Module {
  char *filename;
  struct SymbolTable *table;
};

struct Modules {
  struct Hashmap *exports;
  char *folder_name;
  struct Args *args;

  struct Module **loads;
  size_t length;
  size_t capacity;
};

struct SymbolTable *load_module(struct Modules *modules, struct Arena *arena, char *path, uint8_t required_main);
