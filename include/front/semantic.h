#pragma once

#include <utils/modules.h>
#include <front/parser.h>
#include <utils/symbols.h>

struct SymbolTable {
  struct Scope *scope;
  struct Hashmap *exports;
  struct Program *program;
  int loop;
};

void semantic(struct SymbolTable *table, struct Module *modules, uint8_t main_file);
struct Symbol *resolveExpr(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExpr(struct SymbolTable *table, struct Expr *expr);
