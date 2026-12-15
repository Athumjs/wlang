#include "back/backs.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <utils/error.h>
#include <stdio.h>
#include <utils/helpers.h>

struct Hashmap *load_module(struct Module *modules, struct Arena *arena, char *path, uint8_t is_main_file, uint8_t required_main) {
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

  struct Program program = {0};
  program.filename = path;
  program.arena = arena;
  program.capacity = 256;
  program.decls = arena_alloc(arena, program.capacity * sizeof(struct Decl *));
  program.length = 0;

  if (is_main_file) {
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
    program.decls[program.length++] = decl;
  }

  struct SymbolTable table = {0};
  table.scope = arena_alloc(arena, sizeof(struct Scope));
  table.scope->symbols = hashmap_new(arena, 128);
  table.exports = hashmap_new(arena, 8);
  table.scope->prev = NULL;
  table.scope->expectType = NULL;
  table.scope->retType = NULL;
  table.scope->currentStruct = NULL;
  table.program = &program;
  table.loop = 0;
  table.modules = modules;

  char main_resolved[PATH_MAX];
  char *abs_path = get_realpath(path, main_resolved);
  if (abs_path != NULL) {
    size_t abs_len = strlen(abs_path);
    char *cache_str = arena_alloc(arena, abs_len + 1);
    memcpy(cache_str, abs_path, abs_len + 1);

    struct String *cache_key = arena_alloc(arena, sizeof(struct String));
    *cache_key = (struct String){ .start = cache_str, .length = abs_len };

    if (hashmap_get(modules->exports, cache_key) == NULL) {
      struct Module *mod = arena_alloc(arena, sizeof(struct Module));
      mod->exports = table.exports;
      hashmap_set(modules->exports, cache_key, mod, arena);
    }
  }

  struct IRModule ir = {0};
  int len = strlen(path);
  ir.name = arena_alloc(arena, len + 1);
  memcpy(ir.name, path, len + 1);
  char *last_dot = strrchr(ir.name, '.');
  if (last_dot != NULL)
    *last_dot = '\0';
  for (int i = 0; ir.name[i] != '\0'; i++)
    if (ir.name[i] == '.' || ir.name[i] == '/' || ir.name[i] == '\\' || ir.name[i] == ':' || ir.name[i] == '-') ir.name[i] = '_';
  ir.globals_cap = 4;
  ir.globals = arena_alloc(arena, ir.globals_cap * sizeof(struct IRGlobal));
  ir.globals_len = 0;
  ir.functions_cap = 4;
  ir.functions = arena_alloc(arena, ir.functions_cap * sizeof(struct IRFunction));
  ir.functions_len = 0;

  lexer(path, code, &tokens, arena);
  parser(&tokens, &program);
  semantic(&table, required_main);
  if (!is_main_file && (modules->args->only_asm || modules->args->only_obj))
    return table.exports;
  loweringAST(&program, &ir, is_main_file && modules->args->show_mir);
  char *obj_name = backs(&ir, &program, modules->folder_name, modules->args->only_asm, is_main_file && modules->args->show_lir, required_main);

  if (modules->objs_len == modules->objs_cap) {
    modules->objs_cap *= 2;
    modules->objs = realloc(modules->objs, modules->objs_cap * sizeof(char *));
  }

  modules->objs[modules->objs_len++] = obj_name;
  return table.exports;
}
