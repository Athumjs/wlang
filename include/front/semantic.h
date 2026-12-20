#pragma once

#include <utils/modules.h>
#include <front/parser.h>
#include <utils/symbols.h>

struct SymbolTable {
  struct Scope *scope;
  struct Hashmap *exports;
  struct Program *program;
  struct Modules *modules;
  int loop;
};

void semantic(struct SymbolTable *table, uint8_t required_main);
struct Symbol *resolveExpr(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExpr(struct SymbolTable *table, struct Expr *expr);
