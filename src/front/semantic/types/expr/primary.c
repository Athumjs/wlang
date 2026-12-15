#include "../../semantic.h"
#include "expr.h"
#include <utils/hashmap.h>
#include <utils/error.h>

static struct Type *newTypeFunc(struct SymbolTable *table, struct Type **t, int pl, struct Param *ps) {
  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Function;
  resolveType(table, t);
  type->type_function.retType = *t;
  type->type_function.params_len = pl;
  type->type_function.params = arena_alloc(table->program->arena, type->type_function.params_len * sizeof(struct Type *));
  for (int i = 0; i < type->type_function.params_len; i++) {
    resolveType(table, &ps[i].type);
    type->type_function.params[i] = ps[i].type;
  }
  return type;
}

static uint8_t flowNever(struct Flow *flow) {
  return !flow->next && !flow->return_ && !flow->break_ && !flow->continue_;
}

struct Type *typeExprCallback(struct SymbolTable *table, struct Expr *expr) {
  table->scope = expr->expr_callback.scope;
  table->scope->expectType = expr->expr_callback.retType;

  struct Flow flow = typeStmt(table, expr->expr_callback.body);

  if (flow.next && !cmpTP(table->scope->expectType, Primitive_Void))
    errorLang(table->program->filename, expr->line, expr->column, "non-void function does not return a value in all control paths");

  if (!flowNever(&flow) && table->scope->retType == NULL && !cmpTP(table->scope->expectType, Primitive_Void))
    errorLang(table->program->filename, expr->line, expr->column, "non-void function does not return a value");

  if (expr->expr_callback.retType->kind == Type_Auto) {
    expr->expr_callback.retType = table->scope->retType;
    table->scope->expectType = table->scope->retType;
  }

  if (table->scope->retType == NULL && !cmpTP(table->scope->expectType, Primitive_Void))
    errorLang(table->program->filename, expr->line, expr->column, "non-void function does not return a value");

  exitScope(table);
  expr->type = newTypeFunc(table, &expr->expr_callback.retType, expr->expr_callback.params_len, expr->expr_callback.params);
  return expr->type;
}

struct Type *typeExprStruct(struct SymbolTable *table, struct Expr *expr) { 
  struct Symbol *type = table->scope->varType->type_named.symbol;

  for (int i = 0; i < expr->expr_struct.fields_len; i++) {
    struct Field *f1 = &expr->expr_struct.fields[i];
    struct Symbol *f2 = hashmap_get(type->symbol_struct.public, &f1->name);

    if (f2 == NULL) {
      errorLang(table->program->filename, f1->line, f1->column, "cannot find name '%.*s'",
          f1->name.length, f1->name.start);
    }

    struct Type *t = table->scope->varType;
    table->scope->varType = f2->type;
    struct Type *value = typeExpr(table, f1->expr);
    table->scope->varType = t;

    if (!cmpTT(value, f2->type) && !canImplicitConvert(value, f2->type)) {
      struct String t1 = getType(value, table->program->arena);
      struct String t2 = getType(f2->type, table->program->arena);
      errorLang(table->program->filename, f1->line, f1->column, "type '%.*s' is not assignable to type '%.*s'",
          t1.length, t1.start, t2.length, t2.start);
    }

    if (!cmpTT(value, f2->type)) {
      struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
      exp->kind = Expr_Cast;
      exp->type = f2->type;
      exp->line = f1->line;
      exp->column = f1->column;
      exp->expr_cast.value = f1->expr;
      exp->expr_cast.type = f2->type;
      f1->expr = exp;
    }
  }

  expr->type = table->scope->varType;
  return expr->type;
}

struct Type *typeExprArray(struct SymbolTable *table, struct Expr *expr) {
  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Array;

  if (table->scope->varType->kind == Type_Auto) {
    type->type_array.base = typeExpr(table, expr->expr_array.exprs[0]);
    type->type_array.expr_resolved = expr->expr_array.exprs_len;
  } else {
    if (table->scope->varType->kind != Type_Array) {
      if (table->scope->varType->kind != Type_Slice) {
        struct String str = getType(table->scope->varType, table->program->arena);
        errorLang(table->program->filename, expr->line, expr->column, "expected '%.*s'", str.length, str.start);
      }

      type->type_array.base = table->scope->varType->type_slice;
      type->type_array.expr_resolved = expr->expr_array.exprs_len;
    } else {
      type->type_array.base = table->scope->varType->type_array.base;
      if (table->scope->varType->type_array.expr != NULL) {
        type->type_array.expr = table->scope->varType->type_array.expr;
        type->type_array.expr_resolved = resolveSizeArray(table->program->filename, table->scope->varType->type_array.expr);
      } else type->type_array.expr_resolved = expr->expr_array.exprs_len;
    }
  }

  if (table->scope->varType->kind != Type_Auto && 
      type->type_array.expr_resolved < expr->expr_array.exprs_len)
    errorLang(table->program->filename, expr->line, expr->column, "excess elements in array");

  struct Type *prev = table->scope->varType;
  for (int i = 0; i < expr->expr_array.exprs_len; i++) {
    table->scope->varType = type->type_array.base;
    struct Type *value = typeExpr(table, expr->expr_array.exprs[i]);

    if (!cmpTT(value, type->type_array.base) && !canImplicitConvert(value, type->type_array.base)) {
      struct String s1 = getType(value, table->program->arena);
      struct String s2 = getType(type->type_array.base, table->program->arena);
      errorLang(table->program->filename, expr->line, expr->column, "type '%.*s' is not assignable to type '%.*s'",
          s1.length, s1.start, s2.length, s2.start);
    }

    if (i == 0 && prev->kind != Type_Auto && type->type_array.base->kind == Type_Array)
      type->type_array.base = value;
  }
  table->scope->varType = prev;
  expr->type = type;

  if (table->scope->varType->kind == Type_Slice) {
    struct Expr *arr_expr = arena_alloc(table->program->arena, sizeof(struct Expr));
    *arr_expr = *expr;

    struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
    *type = *table->scope->varType;

    expr->kind = Expr_Cast;
    expr->type = type;
    expr->expr_cast.value = arr_expr;
    expr->expr_cast.type = type;
  }

  return expr->type;
}

struct Type *typeExprLiteral(struct SymbolTable *table, struct Expr *expr) {
  if (expr->expr_literal.kind == LITERAL_INTEGER) {
    if (expr->expr_literal.literal.numInt > 2147483647LL || expr->expr_literal.literal.numInt < -2147483648LL)
      expr->type = typePrimitive(table, Primitive_Long);
    else expr->type = typePrimitive(table, Primitive_Integer);
    expr->type->type_primitive.is_constant = 1;
    return expr->type;
  }

  if (expr->expr_literal.kind == LITERAL_LONG) {
    expr->type = typePrimitive(table, Primitive_Long);
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_UINTEGER) {
    if (expr->expr_literal.literal.numUint > 4294967295ULL)
      expr->type = typePrimitive(table, Primitive_Ulong);
    else expr->type = typePrimitive(table, Primitive_Uinteger);
    expr->type->type_primitive.is_constant = 1;
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_ULONG) {
    expr->type = typePrimitive(table, Primitive_Ulong);
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_FLOAT) {
    expr->type = typePrimitive(table, Primitive_Float);
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_DOUBLE) {
    expr->type = typePrimitive(table, Primitive_Double);
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_CHAR) {
    expr->type = typePrimitive(table, Primitive_Char);
    return expr->type;
  }

  else if (expr->expr_literal.kind == LITERAL_STRING) {
    struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));

    if (table->scope->varType == NULL) {
      type->kind = Type_Pointer;
      type->type_pointer.base = typePrimitive(table, Primitive_Char);
      expr->type = type;
      return expr->type;
    }

    if (table->scope->varType->kind != Type_Array && table->scope->varType->kind != Type_Auto && table->scope->varType->kind != Type_Slice) {
      type->kind = Type_Pointer;
      type->type_pointer.base = typePrimitive(table, Primitive_Char);
      expr->type = type;
      return expr->type;
    }

    type->kind = Type_Array;
    type->type_array.is_string = 1;

    if (table->scope->varType->kind == Type_Auto) {
      struct Type *typebase = arena_alloc(table->program->arena, sizeof(struct Type));
      typebase->kind = Type_Primitive;
      typebase->type_primitive.type = Primitive_Char;
      type->type_array.base = typebase;
      type->type_array.expr_resolved = expr->expr_literal.literal.string.length + 1;
    } else {
      type->type_array.base = table->scope->varType->type_array.base;
      if (table->scope->varType->type_array.expr != NULL) {
        type->type_array.expr = table->scope->varType->type_array.expr;
        type->type_array.expr_resolved = resolveSizeArray(table->program->filename, table->scope->varType->type_array.expr);
      } else type->type_array.expr_resolved = expr->expr_literal.literal.string.length + 1;
    }

    if (type->type_array.expr_resolved < expr->expr_literal.literal.string.length + 1)
      errorLang(table->program->filename, expr->line, expr->column, "excess elements in array");

    if (!cmpTP(type->type_array.base, Primitive_Char))
      errorLang(table->program->filename, expr->line, expr->column, "incompatible types");

    expr->type = type;
    return expr->type;
  }

  else {
    expr->type = typePrimitive(table, Primitive_Boolean);
    return expr->type;
  }
}

struct Type *typeExprTemplate(struct SymbolTable *table, struct Expr *expr) {
  for (int i = 0; i < expr->expr_template.parts_len; i++)
    typeExpr(table, expr->expr_template.parts[i]);

  struct Type *type = arena_alloc(table->program->arena, sizeof(struct Type));
  type->kind = Type_Slice;
  type->type_slice = typePrimitive(table, Primitive_Char);

  expr->type = type;
  return expr->type;
}

struct Type *typeExprThis(struct SymbolTable *table, struct Expr *expr) {
  if (expr->expr_this.str.start == NULL) {
    expr->type = expr->expr_this.symbol->type;
    return expr->type;
  }

  struct Symbol *member = hashmap_get(table->scope->currentStruct->symbol_struct.public, &expr->expr_this.str);
  if (member == NULL) member = hashmap_get(table->scope->currentStruct->symbol_struct.private, &expr->expr_this.str);

  expr->type = member->type;
  return member->type;
}

struct Type *typeExprIdentifier(struct SymbolTable *table, struct Expr *expr) {
  struct Symbol *symbol = expr->kind == Expr_Namespace ? expr->expr_namespace.symbol : expr->expr_identifier.symbol;
  expr->type = symbol->type;
  return symbol->type;
}

struct Type *typeExprSizeof(struct SymbolTable *table, struct Expr *expr) {
  resolveType(table, &expr->expr_sizeof);
  expr->type = typePrimitive(table, Primitive_Ulong);
  return expr->type;
}
