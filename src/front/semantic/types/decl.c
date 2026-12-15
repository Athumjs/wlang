#include "../semantic.h"
#include "./expr/expr.h"
#include <utils/error.h>

void typeVar(struct SymbolTable *table, struct Decl *decl) {
  for (int i = 0; i < decl->decl_variable.vars_len; i++) {
    struct Var *var = &decl->decl_variable.vars[i];
    table->scope->varType = var->type;
    if (var->expr != NULL) {
      struct Type *ret = typeExpr(table, var->expr);

      if (var->type->kind == Type_Auto) {
        struct Symbol *lvalue = var->symbol;
        struct Type *base = ret;
        while (base != NULL && base->kind == Type_Array)
          base = base->type_array.base;
        if (base != NULL && base->kind == Type_Primitive)
          base->type_primitive.is_constant = 0;
        lvalue->type = ret;
        var->type = ret;
      }

      if (isInteger(var->type)  && isInteger(ret)) {
        var->expr->type = var->type;
        ret = var->type;
      }

      if (!canImplicitConvert(ret, var->type)) {
        struct String s1 = getType(ret, table->program->arena);
        struct String s2 = getType(var->type, table->program->arena);
        errorLang(table->program->filename, decl->line, decl->column, "type '%.*s' is not assignable to type '%.*s'",
            s1.length, s1.start, s2.length, s2.start);
      }

      if (!cmpTT(ret, var->type)) {
        struct Expr *exp = arena_alloc(table->program->arena, sizeof(struct Expr));
        exp->kind = Expr_Cast;
        exp->type = var->type;
        exp->line = var->line;
        exp->column = var->column;
        exp->expr_cast.value = var->expr;
        exp->expr_cast.type = var->type;
        var->expr = exp;
      }

      if (var->type->kind == Type_Array) {
        struct Symbol *lvalue = var->symbol;
        lvalue->type = ret;
        var->type = ret;
      }
    } else if (var->type->kind == Type_Array) {
      var->type->type_array.expr_resolved = resolveSizeArray(table->program->filename, var->type->type_array.expr);
      struct Symbol *lvalue = var->symbol;
      lvalue->type = var->type;
    }

    if (var->symbol->type->kind == Type_Named || var->symbol->type->kind == Type_Slice ||
            (var->symbol->type->kind == Type_Array && !var->symbol->type->type_array.is_string))
      var->symbol->needAlloca = 1;

    table->scope->varType = NULL;
  }
}

void typeDecl(struct SymbolTable *table, struct Decl *decl) {
  if (decl->kind == Decl_Variable) typeVar(table, decl);
}
