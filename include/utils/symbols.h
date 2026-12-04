#pragma once

#include <utils/literal.h>
#include <front/semantic.h>
#include <utils/ir.h>

struct SymbolTable;

enum SymbolKind {
  Symbol_Namespace,
  Symbol_Variable,
  Symbol_Function,
  Symbol_Enum,
  Symbol_EnumValue,
  Symbol_Struct
};

struct Symbol {
  enum SymbolKind kind;
  struct String name;
  struct Type *type;
  uint8_t isGlobal;
  uint8_t needAlloca;
  int64_t index;
  int line;
  int column;

  union {
    struct {
      struct Hashmap *items;
    } symbol_namespace;

    struct {
      uint8_t isConst;
      uint8_t is_extern;
    } symbol_variable;

    struct {
      struct Param *params;
      size_t params_len;
      uint8_t is_extern;
    } symbol_function;

    struct {
      struct Hashmap *items;
    } symbol_enum;

    struct {
      struct Expr *expr;
    } symbol_enumvalue;

    struct {
      struct Hashmap *public;
      struct Hashmap *private;
      struct IRType type;
    } symbol_struct;
  };
};

struct Scope {
  struct Hashmap *symbols;
  struct Scope *prev;
  struct Type *retType;
  struct Type *expectType;
  struct Type *varType;
  struct Symbol *currentStruct;
  uint8_t onLoop;
};

void enterScope(struct SymbolTable *table);
void exitScope(struct SymbolTable *table);
struct Symbol *findSymbol(struct Scope *scope, struct String *name);
void addSymbol(struct SymbolTable *table, struct Symbol *symbol);
