#include <middle/mangle.h>
#include <stdio.h>
#include <string.h>

void mangleVar(struct Decl *decl, const char *name, struct Arena *arena) {
  for (int i = 0; i < decl->decl_variable.vars_len; i++) {
    struct Var *var = &decl->decl_variable.vars[i];
    int len = strlen(name) + var->name.length + 5;
    char *buffer = arena_alloc(arena, len);
    snprintf(buffer, len, "_W_%s_%.*s", name, var->name.length, var->name.start);
    var->name = (struct String){ .start = buffer, .length = len - 1 };
    var->symbol->name = var->name;
  }
}

void mangleFunc(struct Decl *decl, const char *name, struct Arena *arena) {
  if (decl->decl_function.name.length == 4 && memcmp(decl->decl_function.name.start, "main", 4) == 0)
    return;
  int len = strlen(name) + decl->decl_function.name.length + 5;
  char *buffer = arena_alloc(arena, len);
  snprintf(buffer, len, "_W_%s_%.*s", name, decl->decl_function.name.length, decl->decl_function.name.start);
  decl->decl_function.name = (struct String){ .start = buffer, .length = len - 1 };
  decl->decl_function.symbol->name = decl->decl_function.name;
}

void mangleStruct(struct Decl *decl, const char *name, struct Arena *arena) {
  for (int i = 0; i < decl->decl_struct.methods_len; i++) {
    struct Method *method = &decl->decl_struct.methods[i];
    int len = strlen(name) + decl->decl_struct.name.length + method->name.length + 6;
    char *buffer = arena_alloc(arena, len);
    snprintf(buffer, len, "_W_%s_%.*s_%.*s", name, decl->decl_struct.name.length, decl->decl_struct.name.start, method->name.length, method->name.start);
    struct Symbol *symbol = NULL;

    if (!method->private) {
      symbol = hashmap_get(decl->decl_struct.symbol->symbol_struct.public, &method->name);
    } else symbol = hashmap_get(decl->decl_struct.symbol->symbol_struct.private, &method->name);

    method->name = (struct String){ .start = buffer, .length = len - 1 };
    symbol->name = method->name;
  }
}

void resolveMangle(const char *name, struct Program *program) {
  for (int i = 0; i < program->length; i++) {
    struct Decl *decl = program->decls[i];
    if (decl->attr.no_mangle) continue;
    if (decl->kind == Decl_Public) decl = decl->decl_public;
    else if (decl->kind == Decl_Private) decl = decl->decl_private;

    if (decl->kind == Decl_Variable) mangleVar(decl, name, program->arena);
    else if (decl->kind == Decl_Function) mangleFunc(decl, name, program->arena);
    else if (decl->kind == Decl_Struct) mangleStruct(decl, name, program->arena);
  }
}
