#include "../semantic.h"
#include <utils/hashmap.h>
#include <utils/error.h>

static inline uint8_t isCallable(struct Symbol *symbol) {
  return symbol != NULL && symbol->type->kind == Type_Function;
}

struct Symbol *resolveExprCall(struct SymbolTable *table, struct Expr *expr) {
  struct Symbol *callee = resolveExpr(table, expr->expr_call.callee);

  if (!isCallable(callee)) {
    errorLang(table->program->filename, expr->line, expr->column, "this expression is not callable");
  }

  for (int i = 0; i < expr->expr_call.args_len; i++)
    resolveExpr(table, expr->expr_call.args[i]);

  expr->expr_call.is_extern = callee->symbol_function.is_extern;
  return callee;
}

static inline uint8_t isMemberAcessible(struct Symbol *symbol) {
  return symbol != NULL && (symbol->kind == Symbol_Variable || symbol->kind == Symbol_Enum || symbol->kind == Symbol_Struct);
}

struct Symbol *resolveExprMember(struct SymbolTable *table, struct Expr *expr) {
  struct Symbol *obj = resolveExpr(table, expr->expr_member.obj);

  if (!isMemberAcessible(obj))
    errorLang(table->program->filename, expr->line, expr->column, "member reference base type is not a structure");

  if (obj->kind == Symbol_Struct) {
    struct Symbol *member = hashmap_get(obj->symbol_struct.public, &expr->expr_member.member->expr_identifier.name);
    if (member == NULL)
      errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in '%.*s'",
          expr->expr_member.member->expr_identifier.name.length, expr->expr_member.member->expr_identifier.name.start, obj->name.length, obj->name.start);
    expr->expr_member.member->expr_identifier.symbol = member;
    return member;
  }

  struct Symbol *member = NULL;
  if (obj->kind == Symbol_Variable) {
    struct Type *type = obj->type;

    while (type->kind == Type_Pointer)
      type = type->type_pointer.base;

    if (type->kind != Type_Named) return obj;
    struct Symbol *symbol = type->type_named.symbol;
    member = hashmap_get(symbol->symbol_struct.public, &expr->expr_member.member->expr_identifier.name);
  } else member = hashmap_get(obj->symbol_enum.items, &expr->expr_member.member->expr_identifier.name);

  if (member == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in '%.*s'",
        expr->expr_member.member->expr_identifier.name.length, expr->expr_member.member->expr_identifier.name.start, obj->name.length, obj->name.start);

  expr->expr_member.member->expr_identifier.symbol = member;
  return member;
}

static inline uint8_t isArray_Slice_or_Pointer(struct Type *type) {
  return type->kind == Type_Array || type->kind == Type_Pointer || type->kind == Type_Slice;
}

struct Symbol *resolveExprIndex(struct SymbolTable *table, struct Expr *expr) {
  struct Symbol *base = resolveExpr(table, expr->expr_index.base);

  if (base->type->kind != Type_Auto && !isArray_Slice_or_Pointer(base->type)) {
    errorLang(table->program->filename, expr->line, expr->column, "subscripted value is not an array, slice or pointer");
  }

  resolveExpr(table, expr->expr_index.index);
  return base;
}
