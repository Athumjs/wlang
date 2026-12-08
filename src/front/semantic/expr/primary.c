#include "../semantic.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utils/hashmap.h>
#include <utils/error.h>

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
  #include <unistd.h>
  #define PATH_SEP '/'
#endif

static char *get_realpath(const char *path, char *resolved_buf) {
#ifdef _WIN32
  if (realpath(resolved_buf, path, PATH_MAX) == NULL) return NULL;
  if (access(resolved_buf, F_OK) != 0) return NULL;
  return resolved_buf;
#else
  return realpath(path, resolved_buf);
#endif
}

static struct Symbol *newSymbol(struct SymbolTable *table, enum SymbolKind k, int l, int c, struct String n, struct Type *t) {
  struct Symbol *symbol = arena_alloc(table->program->arena, sizeof(struct Symbol));
  symbol->kind = k;
  symbol->line = l;
  symbol->column = c;
  symbol->name = n;
  symbol->type = t;
  return symbol;
}

static void addSymbolParam(struct SymbolTable *table, struct Param *param, uint8_t isConst) {
  resolveType(table, &param->type);
  struct Symbol *symbol = newSymbol(table, Symbol_Variable, param->line, param->column, param->name, param->type);
  symbol->symbol_variable.isConst = isConst;
  addSymbol(table, symbol);
}

struct Symbol *resolveExprCallback(struct SymbolTable *table, struct Expr *expr) {
  resolveType(table, &expr->expr_callback.retType);
  enterScope(table);
  table->scope->expectType = expr->expr_callback.retType;
  expr->expr_callback.scope = table->scope;
  for (int i = 0; i < expr->expr_callback.params_len; i++)
    addSymbolParam(table, &expr->expr_callback.params[i], 0);

  if (expr->expr_callback.body->kind == Stmt_Block)
    expr->expr_callback.body->stmt_block.scope = table->scope;

  resolveStmt(table, expr->expr_callback.body);
  if (expr->expr_callback.body->kind != Stmt_Block) exitScope(table);
  return NULL;
}

struct Symbol *resolveExprStruct(struct SymbolTable *table, struct Expr *expr) {
  if (table->scope->varType->kind == Type_Auto)
    errorLang(table->program->filename, expr->line, expr->column, "cannot infer type of struct literal");

  if (table->scope->varType->kind != Type_Named)
    errorLang(table->program->filename, expr->line, expr->column, "expected expression");

  struct Symbol *type = table->scope->varType->type_named.symbol;
  expr->expr_struct.symbol = type;

  if (type == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "cannot find name '%.*s'", 
        table->scope->varType->type_named.name.length, table->scope->varType->type_named.name.start);

  if (type->kind != Symbol_Struct) {
    struct String str = getType(table->scope->varType, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "expected '%.*s'", str.length, str.start);
  }

  for (int i = 0; i < expr->expr_struct.fields_len; i++) {
    struct Field *f1 = &expr->expr_struct.fields[i];
    struct Symbol *f2 = hashmap_get(type->symbol_struct.public, &f1->name);

    if (f2 == NULL)
      errorLang(table->program->filename, f1->line, f1->column, "cannot find name '%.*s'",
          f1->name.length, f1->name.start);

    f1->index = f2->index;
    if (f1->expr == NULL) {
      f1->expr = arena_alloc(table->program->arena, sizeof(struct Expr));
      memset(f1->expr, 0, sizeof(struct Expr));
      f1->expr->kind = Expr_Identifier;
      f1->expr->line = f1->line;
      f1->expr->column = f2->column;
      f1->expr->expr_identifier.symbol = f2;
      f1->expr->expr_identifier.name = f1->name;
    }

    struct Type *prev = table->scope->varType;
    table->scope->varType = f2->type;
    resolveExpr(table, f1->expr);
    table->scope->varType = prev;
  }
  return NULL;
}

struct Symbol *resolveExprArray(struct SymbolTable *table, struct Expr *expr) {
  struct Type *prev = table->scope->varType;
 
  if (prev != NULL && prev->kind != Type_Auto) {
    if (prev->kind == Type_Array) {
      if (prev->type_array.expr->kind == Expr_Identifier)
        errorLang(table->program->filename, expr->line, expr->column, "array size must be a constant expression");
      table->scope->varType = prev->type_array.base;
    }
  }

  for (int i = 0; i < expr->expr_array.exprs_len; i++)
    resolveExpr(table, expr->expr_array.exprs[i]);

  table->scope->varType = prev;
  return NULL;
}

struct Symbol *resolveExprThis(struct SymbolTable *table, struct Expr *expr) {
  if (table->scope->currentStruct == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "'this' outside of struct method");

  if (expr->expr_this.str.start == NULL) {
    expr->expr_this.symbol = table->scope->currentStruct;
    return table->scope->currentStruct;
  }

  struct Symbol *member = hashmap_get(table->scope->currentStruct->symbol_struct.public, &expr->expr_this.str);
  if (member == NULL) member = hashmap_get(table->scope->currentStruct->symbol_struct.private, &expr->expr_this.str);
 
  if (member == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in '%.*s'",
        expr->expr_this.str.length, expr->expr_this.str.start, table->scope->currentStruct->name.length, table->scope->currentStruct->name.start);

  expr->expr_this.symbol = table->scope->currentStruct;
  return member;
}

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

struct Symbol *resolveExprTemplate(struct SymbolTable *table, struct Expr *expr) {
  struct String std_n = (struct String){
    .start = "std",
    .length = 3
  };
  struct String string_n = (struct String){
    .start = "string",
    .length = 6
  };
  struct String name = (struct String){
    .start = "StringBuilder",
    .length = 13
  };
  struct Symbol *std = findSymbol(table->scope, &std_n);
  struct Symbol *string = NULL;

  if (std != NULL)
    string = hashmap_get(std->symbol_namespace.items, &string_n);

  struct Symbol *symbol = NULL;

  if (string != NULL)
    symbol = hashmap_get(string->symbol_namespace.items, &name);

  if (symbol == NULL) {
    char exec_dir[PATH_MAX];
    get_exe_dir(exec_dir, sizeof(exec_dir));
    char *path = arena_alloc(table->program->arena, strlen(exec_dir) + strlen("stdstring.w") + 32);
    sprintf(path, "%s%cstd%cstring.w", exec_dir, PATH_SEP, PATH_SEP);
    if (access(path, F_OK) != 0)
      sprintf(path, "%s%c..%clib%cwlang%cstd%cstring.w", exec_dir, PATH_SEP, PATH_SEP, PATH_SEP, PATH_SEP, PATH_SEP);

    char resolved_buf[PATH_MAX];
    char *abs_path = get_realpath(path, resolved_buf);
    size_t abs_len = strlen(abs_path);
    char *cache_str = arena_alloc(table->program->arena, abs_len + 1);
    memcpy(cache_str, abs_path, abs_len +  1);
    struct String *cache_key = arena_alloc(table->program->arena, sizeof(struct String));
    *cache_key = (struct String){
      .start = cache_str,
      .length = abs_len
    };

    struct Module *module = hashmap_get(table->modules->exports, cache_key);

    if (module == NULL) {
      module = arena_alloc(table->program->arena, sizeof(struct Module));
      module->exports = table->exports;
      hashmap_set(table->modules->exports, cache_key, module, table->program->arena);
      module->exports = load_module(table->modules, table->program->arena, cache_str, 0, 0);
    }

    symbol = hashmap_get(module->exports, &name);
    expr->expr_template.symbol = symbol;
  }

  for (int i = 0; i < expr->expr_template.parts_len; i++)
    resolveExpr(table, expr->expr_template.parts[i]);
  return NULL;
}

struct Symbol *resolveExprIdentifier(struct SymbolTable *table, struct Expr *expr) {
  struct Symbol *symbol = findSymbol(table->scope, &expr->expr_identifier.name);
  expr->expr_identifier.symbol = symbol;

  if (symbol == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "cannot find name '%.*s'", expr->expr_identifier.name.length, expr->expr_identifier.name.start);

  return symbol;
}

struct Symbol *resolveExprNamespace(struct SymbolTable *table, struct Expr *expr) {
  struct String *root = &expr->expr_namespace.parts[0];
  struct Symbol *symbol = findSymbol(table->scope, root);

  if (symbol == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "cannot find name '%.*s'", root->length, root->start);

  if (expr->expr_namespace.parts_len > 1 && symbol->kind != Symbol_Namespace)
    errorLang(table->program->filename, expr->line, expr->column, "expected a namespace before '::'");

  for (int i = 1; i < expr->expr_namespace.parts_len; i++) {
    struct String *str = &expr->expr_namespace.parts[i];
    symbol = hashmap_get(symbol->symbol_namespace.items, str);
    if (symbol == NULL)
      errorLang(table->program->filename, expr->line, expr->column, "cannot find name '%.*s'", str->length, str->start);
    if (i < expr->expr_namespace.parts_len - 1 && symbol->kind != Symbol_Namespace)
      errorLang(table->program->filename, expr->line, expr->column, "expected namespace");
  }

  if (symbol->kind == Symbol_Namespace)
    errorLang(table->program->filename, expr->line, expr->column, "cannot use namespace '%.*s' as an expression", symbol->name.length, symbol->name.start);

  expr->expr_namespace.symbol = symbol;
  return symbol;
}
