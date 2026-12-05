#include "../../semantic.h"
#include "expr.h"
#include <string.h>
#include <utils/hashmap.h>
#include <utils/error.h>

struct Type *typeExprCall(struct SymbolTable *table, struct Expr *expr) {
  struct Type *callee = typeExpr(table, expr->expr_call.callee);

  if (callee->kind != Type_Function)
    errorLang(table->program->filename, expr->line, expr->column, "this expression is not callable");

  if (callee->type_function.is_variadic) {
    if (callee->type_function.params_len > expr->expr_call.args_len) {
      errorLang(table->program->filename, expr->line, expr->column, "expected %d arguments, but got %d",
          callee->type_function.params_len, expr->expr_call.args_len);
    }

    struct Type *prev = table->scope->varType;
    table->scope->varType = NULL;
    for (int i = callee->type_function.params_len; i < expr->expr_call.args_len; i++) {
      struct Type *arg = typeExpr(table, expr->expr_call.args[i]);

      if (cmpTP(arg, Primitive_Float)) {
        struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
        exp->kind = Expr_Cast;
        exp->type = typePrimitive(table, Primitive_Double);
        exp->line = expr->line;
        exp->column = expr->column;
        exp->expr_cast.value = expr->expr_call.args[i];
        exp->expr_cast.type = exp->type;
        expr->expr_call.args[i] = exp;
      }

      else if (isInteger(arg) && rankType(arg) < 3) {
        struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
        exp->kind = Expr_Cast;
        exp->type = typePrimitive(table, Primitive_Integer);
        exp->line = expr->line;
        exp->column = expr->column;
        exp->expr_cast.value = expr->expr_call.args[i];
        exp->expr_cast.type = exp->type;
        expr->expr_call.args[i] = exp;
      }
    }
    table->scope->varType = prev;
  } else {
    if (callee->type_function.params_len != expr->expr_call.args_len) {
      errorLang(table->program->filename, expr->line, expr->column, "expected %d arguments, but got %d",
          callee->type_function.params_len, expr->expr_call.args_len);
    }
  } 

  struct Type *prev = table->scope->varType;
  for (int i = 0; i < callee->type_function.params_len; i++) {
    struct Type *param = callee->type_function.params[i];
    table->scope->varType = param;
    struct Type *arg = typeExpr(table, expr->expr_call.args[i]);

    if (arg->kind == Type_Auto) {
      struct Symbol *symbol = expr->expr_call.args[i]->expr_identifier.symbol;
      symbol->type = param;
    }

    if (!cmpTT(arg, param) && !canImplicitConvert(arg, param)) {
      struct String s1 = getType(arg, table->program->arena);
      struct String s2 = getType(param, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column, "type '%.*s' is not assignable to type '%.*s'",
          s1.length, s1.start, s2.length, s2.start);
    }

    if (!cmpTT(arg, param)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = param;
      exp->line = expr->expr_call.args[i]->line;
      exp->column = expr->expr_call.args[i]->column;
      exp->expr_cast.value = expr->expr_call.args[i];
      exp->expr_cast.type = param;
      expr->expr_call.args[i] = exp;
    }
  }
  table->scope->varType = prev;

  expr->type = callee->type_function.retType;
  return callee->type_function.retType;
}

struct Type *typeExprMember(struct SymbolTable *table, struct Expr *expr) {
  struct Type *obj_t = typeExpr(table, expr->expr_member.obj);

  if (obj_t->kind == Type_Pointer) {
    if (obj_t->type_pointer.base->kind == Type_Auto || cmpTP(obj_t, Primitive_Void))
      errorLang(table->program->filename, expr->line, expr->column, "cannot dereference or index pointer of type '*auto' or '*void'");
    obj_t = obj_t->type_pointer.base;
    if (obj_t->kind != Type_Named) {
      struct String s = getType(obj_t, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column,
          "cannot access member '%.*s' of non-struct type '%.*s'",
          expr->expr_member.member->expr_identifier.name.length,
          expr->expr_member.member->expr_identifier.name.start,
          s.length, s.start);
    }
    struct Symbol *symbol = findSymbol(table->scope, &obj_t->type_named.name);
    struct Symbol *member = hashmap_get(symbol->symbol_struct.public, &expr->expr_member.member->expr_identifier.name);
    if (member == NULL)
      errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in '%.*s'",
        expr->expr_member.member->expr_identifier.name.length, expr->expr_member.member->expr_identifier.name.start, obj_t->type_named.name.length, obj_t->type_named.name.start);
    expr->expr_member.member->expr_identifier.symbol = member;
    expr->type = member->type;
    return member->type;
  }

  if (obj_t->kind == Type_Slice) {
    if (expr->expr_member.member->expr_identifier.name.length == 3 &&
        memcmp(expr->expr_member.member->expr_identifier.name.start, "ptr", 3) == 0) {
      expr->type = arena_alloc(table->program->arena, sizeof(struct Type));
      expr->type->kind = Type_Pointer;
      expr->type->type_pointer.base = obj_t->type_slice;
      return expr->type;
    }

    if (expr->expr_member.member->expr_identifier.name.length == 3 &&
        memcmp(expr->expr_member.member->expr_identifier.name.start, "len", 3) == 0) {
      expr->type = typePrimitive(table, Primitive_Ulong);
      return expr->type;
    }

    errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in slice",
        expr->expr_member.member->expr_identifier.name.length, expr->expr_member.member->expr_identifier.name.start);
  }

  struct Symbol *obj = resolveExpr(table, expr->expr_member.obj);
  struct Symbol *member = NULL;
  if (obj->kind == Symbol_Variable) {
    struct Symbol *symbol = expr->expr_member.obj->type->type_named.symbol;
    member = hashmap_get(symbol->symbol_struct.public, &expr->expr_member.member->expr_identifier.name);
  } else member = hashmap_get(obj->symbol_enum.items, &expr->expr_member.member->expr_identifier.name);

  if (member == NULL)
    errorLang(table->program->filename, expr->line, expr->column, "no member named '%.*s' in '%.*s'",
        expr->expr_member.member->expr_identifier.name.length, expr->expr_member.member->expr_identifier.name.start, obj->name.length, obj->name.start);

  expr->expr_member.member->expr_identifier.symbol = member;
  expr->type = member->type;
  return member->type;
}

struct Type *typeExprIndex(struct SymbolTable *table, struct Expr *expr) {
  struct Type *base = typeExpr(table, expr->expr_index.base);

  if (base->kind == Type_Pointer && (base->type_pointer.base->kind == Type_Auto || cmpTP(base, Primitive_Void)))
    errorLang(table->program->filename, expr->line, expr->column, "cannot dereference or index pointer of type '*auto' or '*void'");

  struct Type *index = typeExpr(table, expr->expr_index.index);

  if (!isInteger(index)) {
    errorLang(table->program->filename, expr->line, expr->column, "array subscript is not a integer");
  }

  if (base->kind == Type_Array)
    expr->type = base->type_array.base;
  else if (base->kind == Type_Slice)
    expr->type = base->type_slice;
  else
    expr->type = base->type_pointer.base;

  return expr->type;
}
