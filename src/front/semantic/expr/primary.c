#include "../semantic.h"
#include <linux/limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <utils/hashmap.h>
#include <utils/error.h>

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

static void get_std_path(char exe_path[PATH_MAX]) {
  ssize_t l = readlink("/proc/self/exe", exe_path, PATH_MAX - 1);
  if (l != -1) {
    exe_path[l] = '\0';
    char *last_slash = strrchr(exe_path, '/');
    if (last_slash != NULL)
      *(last_slash + 1) = '\0';
  }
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
    char exec_path[PATH_MAX];
    get_std_path(exec_path);
    char *path = arena_alloc(table->program->arena, strlen(exec_path) + strlen("std/string.w") + 1);
    strcpy(path, exec_path);
    strcat(path, "std/string.w");
    struct String target = { .start = "std/string", .length = 10 };
    struct Module *module = hashmap_get(table->modules->exports, &target);

    if (module == NULL) {
      module = arena_alloc(table->program->arena, sizeof(struct Module));
      module->exports = table->exports;
      hashmap_set(table->modules->exports, &target, module, table->program->arena);
      module->exports = load_module(table->modules, table->program->arena, path, 0);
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

  if (symbol == NULL || (symbol->kind == Symbol_Variable && (expr->line < symbol->line || (expr->line == symbol->line && expr->column < symbol->column))))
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
