#include "semantic.h"
#include <string.h>
#include <utils/error.h>
#include <utils/hashmap.h>

struct Symbol *newSymbol(struct SymbolTable *table, enum SymbolKind k, int l, int c, struct String n, struct Type *t) {
  struct Symbol *symbol = arena_alloc(table->program->arena, sizeof(struct Symbol));
  memset(symbol, 0, sizeof(struct Symbol));
  symbol->kind = k;
  symbol->line = l;
  symbol->column = c;
  symbol->name = n;
  symbol->type = t;
  return symbol;
}

void addSymbolVar(struct SymbolTable *table, struct Var *var, uint8_t isConst, uint8_t isPublic, uint8_t is_extern) {
  resolveType(table, &var->type);
  struct Symbol *symbol = newSymbol(table, Symbol_Variable, var->line, var->column, var->name, var->type);
  symbol->symbol_variable.isConst = isConst;
  symbol->symbol_variable.is_extern = is_extern;
  addSymbol(table, symbol);
  if (isPublic) hashmap_set(table->exports, &var->name, symbol, table->program->arena);
  var->symbol = symbol;
}

uint8_t is_constexpr(struct Expr *expr) {
  if (expr->kind == Expr_Literal) return 1;
  if (expr->kind == Expr_Binary)
    return is_constexpr(expr->expr_binary.left) && is_constexpr(expr->expr_binary.right);
  if (expr->kind == Expr_Array) {
    for (int i = 0; i < expr->expr_array.exprs_len; i++)
      return is_constexpr(expr->expr_array.exprs[i]);
  }
  return 0;
}

void varSymbol(struct SymbolTable *table, struct Decl *decl, uint8_t isPublic) {
  for (int i = 0; i < decl->decl_variable.vars_len; i++) {
    struct Var *var = &decl->decl_variable.vars[i];
    addSymbolVar(table, var, decl->decl_variable.isConst, isPublic, decl->decl_variable.is_extern);
    table->scope->varType = var->type;
    if (var->expr != NULL) {
      if (var->symbol->isGlobal && !is_constexpr(var->expr)) errorLang(table->program->filename, decl->line, decl->column, "Initializer element is not a compile-time constant");

      struct Symbol *symbol = resolveExpr(table, var->expr);
      if (symbol != NULL && !(var->expr->kind == Expr_Unary && var->expr->expr_unary.op == TOKEN_ASTERISK))
        var->symbol->needAlloca = symbol->needAlloca;
    }
    table->scope->varType = NULL;
  }
}

struct Type *newTypeFunc(struct SymbolTable *table, struct Type **t, int pl, struct Param *ps, uint8_t is_extern) {
  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Function;
  resolveType(table, t);
  type->type_function.retType = *t;
  type->type_function.params_len = pl;
  type->type_function.params = arena_alloc(table->program->arena, type->type_function.params_len * sizeof(struct Type *));
  for (int i = 0; i < type->type_function.params_len; i++) {
    if (is_extern) resolveType(table, &ps[i].type);

    if (ps[i].type->kind == Type_Array && ps[i].type->type_array.expr == NULL)
      errorLang(table->program->filename, ps[i].line, ps[i].column, "use slice '[]int' or fixed size 'int[N]' in function parameters");

    type->type_function.params[i] = ps[i].type;
  }
  return type;
}

void funcSymbol(struct SymbolTable *table, struct Decl *decl, uint8_t isPublic) {
  struct Type *type = newTypeFunc(table, &decl->decl_function.retType, decl->decl_function.params_len,
      decl->decl_function.params, decl->decl_function.is_extern);
  type->type_function.is_variadic = decl->decl_function.is_variadic;
  struct Symbol *symbol = newSymbol(table, Symbol_Function, decl->line, decl->column, decl->decl_function.name, type);
  symbol->symbol_function.params = decl->decl_function.params;
  symbol->symbol_function.params_len = decl->decl_function.params_len;
  symbol->symbol_function.is_extern = decl->decl_function.is_extern;
  decl->decl_function.symbol = symbol;
  addSymbol(table, symbol);
  if (isPublic) hashmap_set(table->exports, &decl->decl_function.name, symbol, table->program->arena);
}

struct Type *newTypeNamed(struct SymbolTable *table, struct String name) {
  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Named;
  type->type_named.name = name;
  return type;
}

void enumSymbol(struct SymbolTable *table, struct Decl *decl, uint8_t isPublic) {
  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Enum;
  type->type_enum.name = decl->decl_enum.name;
  struct Symbol *symbol = newSymbol(table, Symbol_Enum, decl->line, decl->column, decl->decl_enum.name, type);
  symbol->symbol_enum.items = hashmap_new(table->program->arena, 8);
  for (int i = 0; i < decl->decl_enum.elems_len; i++) {
    struct Element *elem = &decl->decl_enum.elems[i];

    if (elem->expr == NULL) {
      elem->expr = arena_alloc(table->program->arena, sizeof(struct Expr));
      elem->expr->kind = Expr_Literal;

      if (i > 0 && decl->decl_enum.elems[i - 1].expr->expr_literal.kind == LITERAL_INTEGER) {
        elem->expr->expr_literal.kind = LITERAL_INTEGER;
        elem->expr->expr_literal.literal.numInt = decl->decl_enum.elems[i - 1].expr->expr_literal.literal.numInt + 1;
      } else if (i > 0) {
        elem->expr->expr_literal.kind = LITERAL_UINTEGER;
        elem->expr->expr_literal.literal.numUint = decl->decl_enum.elems[i - 1].expr->expr_literal.literal.numUint + 1;
      } else {
        elem->expr->expr_literal.kind = LITERAL_INTEGER;
        elem->expr->expr_literal.literal.numInt = 0;
      }

      elem->expr->line = elem->line;
      elem->expr->column = elem->column;
    }

    struct Symbol *eSymbol = newSymbol(table, Symbol_EnumValue, elem->line, elem->column, elem->name, type);
    eSymbol->symbol_enumvalue.expr = elem->expr;
    hashmap_set(symbol->symbol_enum.items, &elem->name, eSymbol, table->program->arena);
  }

  decl->decl_enum.symbol = symbol;
  symbol->type->type_enum.symbol = symbol;
  addSymbol(table, symbol);
  if (isPublic) hashmap_set(table->exports, &decl->decl_enum.name, symbol, table->program->arena);
}

void structSymbol(struct SymbolTable *table, struct Decl *decl, uint8_t isPublic) {
  struct Type *type = newTypeNamed(table, decl->decl_struct.name);
  struct Symbol *symbol = newSymbol(table, Symbol_Struct, decl->line, decl->column, decl->decl_struct.name, type);
  type->type_named.symbol = symbol;
  symbol->symbol_struct.public = hashmap_new(table->program->arena, 8);
  symbol->symbol_struct.private = hashmap_new(table->program->arena, 8);
  addSymbol(table, symbol);
  for (int i = 0; i < decl->decl_struct.fields_len; i++) {
    struct Field *field = &decl->decl_struct.fields[i];
    resolveType(table, &field->type);
    struct Symbol *fSymbol = newSymbol(table, Symbol_Variable, field->line, field->column, field->name, field->type);
    fSymbol->symbol_variable.isConst = 0;
    fSymbol->index = i;
    hashmap_set(field->private ? symbol->symbol_struct.private : symbol->symbol_struct.public, &field->name, fSymbol, table->program->arena);
  }

  for (int i = 0; i < decl->decl_struct.methods_len; i++) {
    struct Method *method = &decl->decl_struct.methods[i];
    struct Type *type = newTypeFunc(table, &method->retType, method->params_len, method->params, 0);
    struct Symbol *mSymbol = newSymbol(table, Symbol_Function, method->line, method->column, method->name, type);
    mSymbol->symbol_function.params = method->params;
    mSymbol->symbol_function.params_len = method->params_len;
    hashmap_set(method->private ? symbol->symbol_struct.private : symbol->symbol_struct.public, &method->name, mSymbol, table->program->arena);
  }
  decl->decl_struct.symbol = symbol;
  if (isPublic) hashmap_set(table->exports, &decl->decl_struct.name, symbol, table->program->arena);
}

void resolveSymbols(struct SymbolTable *table) {
  for (int i = 0; i < table->program->length; i++) {
    struct Decl *decl = table->program->decls[i];
    if (decl->kind == Decl_Public) {
      decl = decl->decl_public;
      if (decl->kind == Decl_Variable) varSymbol(table, decl, 1);
      else if (decl->kind == Decl_Function) funcSymbol(table, decl, 1);
      else if (decl->kind == Decl_Enum) enumSymbol(table, decl, 1);
      else if (decl->kind == Decl_Struct) structSymbol(table, decl, 1);
      else errorLang(table->program->filename, decl->line, decl->column, "cannot apply 'public' to this declaration");
    }

    else if (decl->kind == Decl_Private) {
      decl = decl->decl_private;
      if (decl->kind == Decl_Variable) varSymbol(table, decl, 0);
      else if (decl->kind == Decl_Function) funcSymbol(table, decl, 0);
      else if (decl->kind == Decl_Enum) enumSymbol(table, decl, 0);
      else if (decl->kind == Decl_Struct) structSymbol(table, decl, 0);
      else errorLang(table->program->filename, decl->line, decl->column, "cannot apply 'private' to this declaration");
    }

    else if (decl->kind == Decl_Variable) varSymbol(table, decl, 0);
    else if (decl->kind == Decl_Function) funcSymbol(table, decl, 0);
    else if (decl->kind == Decl_Enum) enumSymbol(table, decl, 0);
    else if (decl->kind == Decl_Struct) structSymbol(table, decl, 0);
    continue;
  }
}

void resolveDecl(struct SymbolTable *table, struct Decl *decl) {
  if (decl->kind == Decl_Using) resolveUsing(table, decl);
  else if (decl->kind == Decl_Variable) varSymbol(table, decl, 0);
  else errorLang(table->program->filename, decl->line, decl->column, "this declaration is not allowed in this scope");
}
