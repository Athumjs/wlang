#include "../../semantic.h"
#include "expr.h"
#include <utils/error.h>

struct Type *typeExprAssign(struct SymbolTable *table, struct Expr *expr) {
  struct Type *left = typeExpr(table, expr->expr_binary.left);
  struct Type *right = typeExpr(table, expr->expr_binary.right);

  if (left->kind == Type_Auto) {
    struct Symbol *lvalue = resolveExpr(table, expr->expr_binary.left);
    lvalue->type = right;
    left = right;
  }

  if (!canImplicitConvert(right, left)) {
    struct String s1 = getType(right, table->program->arena);
    struct String s2 = getType(left, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "type '%.*s' is not assignable to type '%.*s'",
        s1.length, s1.start, s2.length, s2.start);
  }

  if (!cmpTT(right, left)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = left;
      exp->line = expr->line;
      exp->column = expr->column;
      exp->expr_cast.value = expr->expr_binary.right;
      exp->expr_cast.type = left;
      expr->expr_binary.right = exp;
  }

  expr->expr_binary.right->type = left;
  expr->type = left;
  return left;
}

struct Type *typeExprTernary(struct SymbolTable *table, struct Expr *expr) {
  struct Type *condition = typeExpr(table, expr->expr_ternary.condition);

  if (!isBoolean(condition)) {
    struct String t = getType(condition, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "operator '?' expected condition of type 'boolean', got '%.*s'",
         t.length, t.start);
  }

  struct Type *left = typeExpr(table, expr->expr_ternary.left);
  struct Type *right = typeExpr(table, expr->expr_ternary.right);

  if (!canImplicitConvert(left, right) && !canImplicitConvert(right, left)) {
    struct String s1 = getType(left, table->program->arena);
    struct String s2 = getType(right, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
        tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
  }

  expr->type = left;
  return expr->type;
}

struct Type *typeExprLogical(struct SymbolTable *table, struct Expr *expr) {
  struct Type *left = typeExpr(table, expr->expr_binary.left);
  struct Type *right = typeExpr(table, expr->expr_binary.right);

  if (!isBoolean(left) || !isBoolean(right)) {
    struct String s1 = getType(left, table->program->arena);
    struct String s2 = getType(right, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
        tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
  }

  expr->type = typePrimitive(table, Primitive_Boolean);
  return expr->type;
}

static inline uint8_t canEquality(struct SymbolTable *table, struct Type *t1, struct Type *t2) {
  if (cmpTP(t1, Primitive_Char) || cmpTP(t2, Primitive_Char) || cmpTP(t1, Primitive_Boolean) || cmpTP(t2, Primitive_Boolean) ||
      t1->kind == Type_Named || t2->kind == Type_Named)
    return cmpTT(t1, t2);

  return canImplicitConvert(t1, t2) || canImplicitConvert(t2, t1);
}

struct Type *typeExprCompare(struct SymbolTable *table, struct Expr *expr) {
  struct Type *left = typeExpr(table, expr->expr_binary.left);
  struct Type *right = typeExpr(table, expr->expr_binary.right);

  if (expr->expr_binary.op == TOKEN_GT || expr->expr_binary.op == TOKEN_GE ||
      expr->expr_binary.op == TOKEN_LT || expr->expr_binary.op == TOKEN_LE) {
    if (!canImplicitConvert(left, right) && !canImplicitConvert(right, left)) {
      struct String s1 = getType(left, table->program->arena);
      struct String s2 = getType(right, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
          tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
    }

    if (canImplicitConvert(left, right) || canImplicitConvert(right, left)) {
      expr->expr_binary.left->type = right;
    } else expr->expr_binary.right->type = left;
  }

  else if (expr->expr_binary.op == TOKEN_EQ || expr->expr_binary.op == TOKEN_NE) {
    if (!canEquality(table, left, right)) {
      struct String s1 = getType(left, table->program->arena);
      struct String s2 = getType(right, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
          tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
    } 
  }

  if (!cmpTT(left, right)) {
    if (canImplicitConvert(left, right) && !isPointer(left)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = right;
      exp->expr_cast.type = right;
      exp->expr_cast.value = expr->expr_binary.left;
      expr->expr_binary.left = exp;
    } 

    if (canImplicitConvert(right, left) && !isPointer(right)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = left;
      exp->expr_cast.type = left;
      exp->expr_cast.value = expr->expr_binary.right;
      expr->expr_binary.right = exp;
    }
  }

  expr->type = typePrimitive(table, Primitive_Boolean);
  return expr->type;
}

struct Type *typeExprBinary(struct SymbolTable *table, struct Expr *expr) {
  struct Type *left = typeExpr(table, expr->expr_binary.left);
  struct Type *right = typeExpr(table, expr->expr_binary.right);

  if (isPointer(left) || isPointer(right)) {
    if (expr->expr_binary.op == TOKEN_MINUS && cmpTT(left, right)) {
      expr->type = typePrimitive(table, Primitive_Long);
      return expr->type;
    }

    else if ((expr->expr_binary.op == TOKEN_PLUS || expr->expr_binary.op == TOKEN_MINUS) && isInteger(right)) {
      expr->type = left;
      return expr->type;
    }

    else if (expr->expr_binary.op == TOKEN_PLUS && isInteger(left)) {
      expr->type = right;
      return expr->type;
    }

    struct String s1 = getType(left, table->program->arena);
    struct String s2 = getType(right, table->program->arena);
    errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
          tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
  }

  if (!canImplicitConvert(left, right) && !canImplicitConvert(right, left)) {
      struct String s1 = getType(left, table->program->arena);
      struct String s2 = getType(right, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column, "operator '%s' cannot be applied to types '%.*s' and '%.*s'",
          tk_names[expr->expr_binary.op], s1.length, s1.start, s2.length, s2.start);
  } 

  if (!cmpTT(left, right)) {
    if (canImplicitConvert(left, right) && !isPointer(left)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = right;
      exp->expr_cast.type = right;
      exp->expr_cast.value = expr->expr_binary.left;
      expr->expr_binary.left = exp;
      expr->type = right;
      return right;
    } 

    if (canImplicitConvert(right, left) && !isPointer(right)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = left;
      exp->expr_cast.type = left;
      exp->expr_cast.value = expr->expr_binary.right;
      expr->expr_binary.right = exp;
      expr->type = left;
      return left;
    }
  }

  expr->type = left;
  return expr->type;
}
