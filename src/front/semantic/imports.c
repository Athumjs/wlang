#include "semantic.h"
#include <stdio.h>
#include <utils/error.h>
#include <stdlib.h>
#include <string.h>
#include <utils/hashmap.h>
#include <limits.h>

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #include <io.h>
  #define F_OK 0
  #define access _access
  #define popen _popen
  #define pclose _pclose
  #define realpath _fullpath
  #define PATH_SEP '\\'
#else
  #include <dirent.h>
  #include <unistd.h>
  #include <libgen.h>
  #define PATH_SEP '/'
#endif

static int get_exe_dir(char *buffer, size_t size) {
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

char *resolvePath(struct Program *program, struct String import) {
  uint8_t has_ext = (import.length >= 2 && memcmp(import.start + import.length - 2, ".w", 2) == 0);
  const char *ext = has_ext ? "" : ".w";
  int ext_len = has_ext ? 0 : 2;
  const char *s1 = strrchr(program->filename, '/');
  const char *s2 = strrchr(program->filename, '\\');
  const char *last = (s1 && s2) ? (s1 > s2 ? s1 : s2) : (s1 ? s1 : s2);
  if (last == NULL) {
    char *path = arena_alloc(program->arena, import.length + ext_len + 1);
    sprintf(path, "%.*s%s", import.length, import.start, ext);
    return path;
  }
  int len = last - program->filename + 1;
  char *path = arena_alloc(program->arena, len + import.length + ext_len + 1);
  memcpy(path, program->filename, len);
  memcpy(path + len, import.start, import.length);
  if (ext_len > 0) memcpy(path + len + import.length, ext, 2);
  path[len + import.length + ext_len] = '\0';
  return path;
}

void resolveImport(struct SymbolTable *table, struct Module *modules, struct Decl *decl) {
  struct String *target = &decl->decl_import.import_local;
  char *path = NULL;

  if (!decl->decl_import.local) {
    struct String *root = &decl->decl_import.import_std.parts[0];
    if (modules->args->no_runtime && root->length == 3 && memcmp(root->start, "std", 3) == 0)
      errorGeneric("cannot import 'std' when '--no-runtime' is enabled");

    size_t len = 1;
    for (int i = 0; i < decl->decl_import.import_std.parts_len; i++) {
      if (i > 0) len++;
      len += decl->decl_import.import_std.parts[i].length;
    }
    char *buffer = arena_alloc(table->program->arena, len);
    buffer[0] = '\0';
    const char sep_str[2] = { PATH_SEP, '\0' };
    for (int i = 0; i < decl->decl_import.import_std.parts_len; i++) {
      if (i > 0) strcat(buffer, sep_str);
      struct String *str = &decl->decl_import.import_std.parts[i];
      strncat(buffer, str->start, str->length);
    }
    target = arena_alloc(table->program->arena, sizeof(struct String));
    *target = (struct String){
      .start = buffer,
      .length = len - 1
    };

    uint8_t found = 0;

    for (int i = 0; i < modules->args->include_paths_len; i++) {
      const char *ipath = modules->args->include_paths[i];
      path = arena_alloc(table->program->arena, strlen(ipath) + len + 8);
      sprintf(path, "%s%c%s.w", ipath, PATH_SEP, buffer);
      if (access(path, F_OK) != 0) continue;
      found = 1;
      break;
    }

    if (!found) {
      char exec_dir[PATH_MAX];
      get_exe_dir(exec_dir, PATH_MAX);
      path = arena_alloc(table->program->arena, strlen(exec_dir) + len + 32);
      sprintf(path, "%s%c%s.w", exec_dir, PATH_SEP, buffer);
      if (access(path, F_OK) != 0)
        sprintf(path, "%s%c..%clib%cwlang%c%s.w", exec_dir, PATH_SEP, PATH_SEP, PATH_SEP, PATH_SEP, buffer);
    }
  } else path = resolvePath(table->program, decl->decl_import.import_local);
  
  char resolved_buf[PATH_MAX];
  char *abs_path = get_realpath(path, resolved_buf);
  if (abs_path == NULL)
    errorLang(table->program->filename, decl->line, decl->column, "cannot find module '%s'", path);
  size_t abs_len = strlen(abs_path);
  char *cache_str = arena_alloc(table->program->arena, abs_len + 1);
  memcpy(cache_str, abs_path, abs_len +  1);

  struct String *cache_key = arena_alloc(table->program->arena, sizeof(struct String));
  *cache_key = (struct String){
    .start = cache_str,
    .length = abs_len
  };

  struct Module *module = hashmap_get(modules->exports, cache_key);

  if (module == NULL) {
    module = arena_alloc(table->program->arena, sizeof(struct Module));
    module->exports = table->exports;
    hashmap_set(modules->exports, cache_key, module, table->program->arena);
    module->exports = load_module(modules, table->program->arena, cache_str, 0, 0);
  }

  struct String *str = malloc(sizeof(struct String));
  *str = *target; 
  struct Symbol *symbol_global = NULL;
  while (str->length > 0) {
    char *slash = memchr(str->start, '/', str->length);
    if (!slash) slash = memchr(str->start, '\\', str->length);
    struct String part_name = (struct String){ str->start, slash ? (slash - str->start) : str->length };
    if (slash == NULL && part_name.length > 2 && memcmp(part_name.start + part_name.length - 2, ".w", 2) == 0)
      part_name.length -= 2;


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
