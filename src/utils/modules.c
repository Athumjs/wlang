#include <utils/modules.h>
#include <front/semantic.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <utils/error.h>
#include <stdio.h>
#include <utils/helpers.h>

struct SymbolTable *load_module(struct Modules *modules, struct Arena *arena, char *path, uint8_t required_main) {
  struct Module *module = arena_alloc(arena, sizeof(struct Module));
  module->filename = path;

  FILE *file = fopen(path, "rb");
  if (file == NULL) errorGeneric("'%s' no such file or directory", path);

  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);
  
  char *code = arena_alloc(arena, size + 1);
  size_t bytes = fread(code, 1, size, file);
  code[bytes] = '\0';
  fclose(file);

  struct Tokens tokens = {0};
  tokens.capacity = 256;
  tokens.token = arena_alloc(arena, tokens.capacity * sizeof(struct Token));
  tokens.length = 0;

  struct Program *program = arena_alloc(arena, sizeof(struct Program));
  program->filename = path;
  program->arena = arena;
  program->capacity = 256;
  program->decls = arena_alloc(arena, program->capacity * sizeof(struct Decl *));
  program->length = 0;

  struct Decl *decl = arena_alloc(arena, sizeof(struct Decl));
  memset(decl, 0, sizeof(struct Decl));
  *decl = (struct Decl) {
    .line = 1,
    .column = 1,
    .kind = Decl_Variable,
    .decl_variable = {
      .is_extern = 0,
      .isConst = 1,
      .vars = arena_alloc(arena, modules->args->defines_len * sizeof(struct Var)),
      .vars_len = modules->args->defines_len
    }
  };

  for (int i = 0; i < modules->args->defines_len; i++) { 
    decl->decl_variable.vars[i] = (struct Var){
       .name = (struct String){
        .start = modules->args->defines[i].name,
        .length = strlen(modules->args->defines[i].name)
      },
      .line = 1,
      .column = 1,
      .expr = arena_alloc(arena, sizeof(struct Expr)),
      .type = NULL,
      .symbol = NULL
    };
    *decl->decl_variable.vars[i].expr = (struct Expr){
      .kind = Expr_Literal,
      .line = 1,
      .column = 1,
      .expr_literal.kind = LITERAL_STRING,
      .expr_literal.literal.string = (struct String){
        .start = modules->args->defines[i].value,
        .length = strlen(modules->args->defines[i].value)
      }
    };
  }
  program->decls[program->length++] = decl;

  struct SymbolTable *table = arena_alloc(arena, sizeof(struct SymbolTable));
  table->scope = arena_alloc(arena, sizeof(struct Scope));
  table->scope->symbols = hashmap_new(arena, 128);
  table->exports = hashmap_new(arena, 8);
  table->scope->prev = NULL;
  table->scope->expectType = NULL;
  table->scope->retType = NULL;
  table->scope->currentStruct = NULL;
  table->program = program;
  table->loop = 0;
  table->modules = modules;
  module->table = table;

  char main_resolved[PATH_MAX];
  char *abs_path = get_realpath(path, main_resolved);
  if (abs_path != NULL) {
    size_t abs_len = strlen(abs_path);
    char *cache_str = arena_alloc(arena, abs_len + 1);
    memcpy(cache_str, abs_path, abs_len + 1);

    struct String *cache_key = arena_alloc(arena, sizeof(struct String));
    *cache_key = (struct String){ .start = cache_str, .length = abs_len };

    if (hashmap_get(modules->exports, cache_key) == NULL)
      hashmap_set(modules->exports, cache_key, module, arena);
  }

  lexer(path, code, &tokens, arena);
  parser(&tokens, program);
  semantic(table, required_main);

  if (modules->length == modules->capacity) {
    size_t oldCap = modules->capacity;
    modules->capacity *= 2;
    struct Module **temp = arena_alloc(arena, modules->capacity * sizeof(struct Module *));
    memcpy(temp, modules->loads, oldCap * sizeof(struct Module *));
    modules->loads = temp;
  }

  modules->loads[modules->length++] = module;
  return table;
}
