#include "semantic.h"
#include <stdio.h>
#include <utils/error.h>
#include <stdlib.h>
#include <string.h>
#include <utils/hashmap.h>
#include <unistd.h>
#include <limits.h>
#include <libgen.h>

char *resolvePath(struct Program *program, struct String import) {
  char *last = strrchr(program->filename, '/');
  if (last == NULL) {
    char *path = arena_alloc(program->arena, import.length + 3);
    sprintf(path, "%.*s.w", import.length, import.start);
    return path;
  }
  int len = last - program->filename + 1;
  char *path = arena_alloc(program->arena, len + import.length + 3);
  memcpy(path, program->filename, len);
  memcpy(path + len, import.start, import.length);
  memcpy(path + len + import.length, ".w", 2);
  path[len + import.length + 2] = '\0';
  return path;
}

void get_std_path(char exe_path[PATH_MAX]) {
  ssize_t l = readlink("/proc/self/exe", exe_path, PATH_MAX - 1);
  if (l != -1) {
    exe_path[l] = '\0';
    char *last_slash = strrchr(exe_path, '/');
    if (last_slash != NULL)
      *(last_slash + 1) = '\0';
  }
}

void resolveImport(struct SymbolTable *table, struct Module *modules, struct Decl *decl) {
  struct String *target = &decl->decl_import.import_local;
  char *path = NULL;

  if (!decl->decl_import.local) {
    size_t len = 1;
    for (int i = 0; i < decl->decl_import.import_std.parts_len; i++) {
      if (i > 0) len++;
      len += decl->decl_import.import_std.parts[i].length;
    }
    char *buffer = arena_alloc(table->program->arena, len);
    buffer[0] = '\0';
    for (int i = 0; i < decl->decl_import.import_std.parts_len; i++) {
      if (i > 0) strcat(buffer, "/");
      struct String *str = &decl->decl_import.import_std.parts[i];
      strncat(buffer, str->start, str->length);
    }
    target = arena_alloc(table->program->arena, sizeof(struct String));
    *target = (struct String){
      .start = buffer,
      .length = len - 1
    };
    char exec_path[PATH_MAX];
    get_std_path(exec_path);
    path = arena_alloc(table->program->arena, strlen(exec_path) + len + 32);
    sprintf(path, "%s%s.w", exec_path, buffer);
    if (access(path, F_OK) != 0)
      sprintf(path, "%s../lib/wlang/%s.w", exec_path, buffer);
  } else path = resolvePath(table->program, decl->decl_import.import_local);
  
  struct Module *module = hashmap_get(modules->exports, target);

  if (module == NULL) {
    module = arena_alloc(table->program->arena, sizeof(struct Module));
    module->exports = table->exports;
    hashmap_set(modules->exports, target, module, table->program->arena);
    module->exports = load_module(modules, table->program->arena, path, 0);
  }

  struct String *str = malloc(sizeof(struct String));
  *str = *target; 
  struct Symbol *symbol_global = NULL;
  while (str->length > 0) {
    char *slash = memchr(str->start, '/', str->length);
    struct String part_name = (struct String){ str->start, slash ? (slash - str->start) : str->length };

    if (memcmp(part_name.start, ".", 1) == 0 || memcmp(part_name.start, "..", 2) == 0) {
      str->start = slash + 1;
      str->length -= part_name.length + 1;
      continue;
    }

    struct Symbol *symbol = NULL;
    uint8_t is_new = 0;

    if (symbol_global == NULL)
      symbol = findSymbol(table->scope, &part_name);
    else symbol = hashmap_get(symbol_global->symbol_namespace.items, &part_name);

    if (symbol == NULL) {
      symbol = arena_alloc(table->program->arena, sizeof(struct Symbol));
      memset(symbol, 0, sizeof(struct Symbol));
      symbol->kind = Symbol_Namespace;
      symbol->line = decl->line;
      symbol->column = decl->column;
      symbol->name = part_name;
      symbol->symbol_namespace.items = hashmap_new(table->program->arena, 8);
      is_new = 1;
    } 

    if (slash != NULL) {
      size_t len = slash - str->start;
      str->start = slash + 1;
      str->length -= len + 1;
    } else {
      size_t len = str->length;
      for (int i = 0; i < module->exports->capacity; i++) {
        if (!module->exports->buckets[i].occupied) continue;
        hashmap_set(symbol->symbol_namespace.items, &module->exports->buckets[i].key, module->exports->buckets[i].value, table->program->arena);
      }
      str->length = 0;
    }

    if (symbol_global != NULL)
      hashmap_set(symbol_global->symbol_namespace.items, &symbol->name, symbol, table->program->arena);
    else if (is_new) addSymbol(table, symbol);
    symbol_global = symbol;
  }
  free(str);
}

void resolveImports(struct SymbolTable *table) {
  for (int i = 0; i < table->program->length; i++) {
    struct Decl *decl = table->program->decls[i];
    if (decl->kind == Decl_Using) resolveUsing(table, decl);
    if (decl->kind != Decl_Import) continue;
    resolveImport(table, table->modules, decl);
  }
}

void resolveUsing(struct SymbolTable *table, struct Decl *decl) {
  struct String *root = &decl->decl_using.parts[0];
  struct Symbol *symbol = findSymbol(table->scope, root);

  if (symbol == NULL)
    errorLang(table->program->filename, decl->line, decl->column, "cannot find name '%.*s'", root->length, root->start);

  for (int i = 1; i < decl->decl_using.parts_len; i++) {
    if (symbol->kind != Symbol_Namespace)
      errorLang(table->program->filename, decl->line, decl->column, "expected namespace");
    struct String *str = &decl->decl_using.parts[i];
    symbol = hashmap_get(symbol->symbol_namespace.items, str);
    if (symbol == NULL)
      errorLang(table->program->filename, decl->line, decl->column, "cannot find name '%.*s'", str->length, str->start);
    if (i < decl->decl_using.parts_len - 1 && symbol->kind != Symbol_Namespace)
      errorLang(table->program->filename, decl->line, decl->column, "expected namespace");
  } 

  if (symbol->kind != Symbol_Namespace)
      errorLang(table->program->filename, decl->line, decl->column, "expected namespace");

  struct Hashmap *symbols = symbol->symbol_namespace.items;
  for (int i = 0; i < symbols->capacity; i++) {
    if (!symbols->buckets[i].occupied) continue;
    hashmap_set(table->scope->symbols, &symbols->buckets[i].key, symbols->buckets[i].value, table->program->arena);
  }
}
