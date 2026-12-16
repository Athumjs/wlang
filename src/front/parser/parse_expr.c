#include "parser.h"
#include <string.h>
#include <utils/error.h>

struct Type *exprType(int *i, struct Tokens *tokens, struct Program *program) {
  struct Type *type = arena_alloc(program->arena, sizeof(struct Type));
  type->line = tokens->token[*i].line;
  type->column = tokens->token[*i].column;

  if (PEEK() == IDENTIFIER) {
    struct String str = CONSUME(IDENTIFIER).string;
    if (str.length == 6 && memcmp(str.start, "typeof", 6) == 0) {
      type->kind = Type_Typeof;
      type->type_typeof.expr = parseExpr(i, tokens, program);
      return type;
    }

    if (PEEK() == TOKEN_DOUBLE_COLON) {
      type->kind = Type_Namespace;
      type->type_namespace.parts = arena_alloc(program->arena, 2 * sizeof(struct String));
      type->type_namespace.parts_cap = 2;
      type->type_namespace.parts_len = 1;
      type->type_namespace.parts[0] = str;

      while (PEEK() == TOKEN_DOUBLE_COLON) {
        CONSUME(TOKEN_DOUBLE_COLON);
        if (type->type_namespace.parts_len == type->type_namespace.parts_cap) {
          size_t oldCap = type->type_namespace.parts_cap;
          type->type_namespace.parts_cap *= 2;
          struct String *temp = arena_alloc(program->arena, type->type_namespace.parts_cap * sizeof(struct String));
          memcpy(temp, type->type_namespace.parts, oldCap * sizeof(struct String));
          type->type_namespace.parts = temp;
        }
        type->type_namespace.parts[type->type_namespace.parts_len++] = CONSUME(IDENTIFIER).string;
      }

      return type;
    }

    type->kind = Type_Named;
    type->type_named.name = str; 
  }

  else if (PEEK() == TOKEN_LPAREN) {
    type->kind = Type_Function;
    type->type_function.params_cap = 0;
    type->type_function.params = NULL;
    type->type_function.params_len = 0;
    CONSUME(TOKEN_LPAREN);

    if (PEEK() != TOKEN_RPAREN) {
      type->type_function.params_cap = 1;
      type->type_function.params = arena_alloc(program->arena, type->type_function.params_cap * sizeof(struct Type *));

      while (1) {
        if (type->type_function.params_len == type->type_function.params_cap) {
          size_t oldCap = type->type_function.params_cap;
          type->type_function.params_cap *= 2;
          struct Type **temp = arena_alloc(program->arena, type->type_function.params_cap * sizeof(struct Type *));
          memcpy(temp, type->type_function.params, oldCap * sizeof(struct Type *));
          type->type_function.params = temp;
        }

        type->type_function.params[type->type_function.params_len++] = exprType(i, tokens, program);
        if (PEEK() == TOKEN_COMMA) CONSUME(TOKEN_COMMA);
        else break;
      }
    }

    CONSUME(TOKEN_RPAREN);
    CONSUME(TOKEN_ARROW);
    type->type_function.retType = exprType(i, tokens, program);
  }

  else if (PEEK() == TOKEN_LBRACKET) {
    type->kind = Type_Slice;
    CONSUME(TOKEN_LBRACKET);
    CONSUME(TOKEN_RBRACKET);
    type->type_slice = exprType(i, tokens, program);
  }

  else if (PEEK() == TOKEN_ASTERISK) {
    type->kind = Type_Pointer;
    CONSUME(TOKEN_ASTERISK);
    type->type_pointer.base = exprType(i, tokens, program);
  }

  while (1) {
    if (PEEK() == TOKEN_LBRACKET) {
      struct Type *temp = arena_alloc(program->arena, sizeof(struct Type));
      temp->line = tokens->token[*i].line;
      temp->column = tokens->token[*i].column;
      temp->kind = Type_Array;
      temp->type_array.base = type;
      CONSUME(TOKEN_LBRACKET);
      temp->type_array.expr = parseExpr(i, tokens, program);
      CONSUME(TOKEN_RBRACKET);
      type = temp;
    }

    else break;
  }

  return type;
}

struct Expr *exprPrimary(int *i, struct Tokens *tokens, struct Program *program) {
  if (PEEK() == TOKEN_LPAREN) {
    CONSUME(TOKEN_LPAREN);
    struct Expr *expr = parseExpr(i, tokens, program);
    CONSUME(TOKEN_RPAREN);
    return expr;
  }

  else if (PEEK() == TOKEN_COLON) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Callback);
    CONSUME(TOKEN_COLON);
    CONSUME(TOKEN_LPAREN);

    if (PEEK() != TOKEN_RPAREN) {
      expr->expr_callback.params_cap = 2;
      expr->expr_callback.params = arena_alloc(program->arena, expr->expr_callback.params_cap * sizeof(struct Param));

      while (1) {
        if (expr->expr_callback.params_len == expr->expr_callback.params_cap) {
          size_t oldCap = expr->expr_callback.params_cap;
          expr->expr_callback.params_cap *= 2;
          struct Param *temp = arena_alloc(program->arena, expr->expr_callback.params_cap * sizeof(struct Param));
          memcpy(temp, expr->expr_callback.params, oldCap * sizeof(struct Param));
          expr->expr_callback.params = temp;
        }

        struct Param param = {
          .line = tokens->token[*i].line,
          .column = tokens->token[*i].column,
          .name = CONSUME(IDENTIFIER).string,
          .type = NULL
        };

        if (PEEK() == TOKEN_COLON) {
          CONSUME(TOKEN_COLON);
          param.type = parseType(i, tokens, program);
        }

        expr->expr_callback.params[expr->expr_callback.params_len++] = param;
        if (PEEK() == TOKEN_COMMA) CONSUME(TOKEN_COMMA);
        else break;
      }
    }

    CONSUME(TOKEN_RPAREN);

    if (PEEK() == TOKEN_COLON) {
      CONSUME(TOKEN_COLON);
      expr->expr_callback.retType = parseType(i, tokens, program);
    }

    expr->expr_callback.body = parseStmt(i, tokens, program);
    return expr;
  }

  else if (PEEK() == TOKEN_LBRACE) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Struct);
    CONSUME(TOKEN_LBRACE);

    if (PEEK() != TOKEN_RBRACE) {
      expr->expr_struct.fields_cap = 2;
      expr->expr_struct.fields = arena_alloc(program->arena, expr->expr_struct.fields_cap * sizeof(struct Field));

      while (1) {
        if (expr->expr_struct.fields_len == expr->expr_struct.fields_cap) {
          size_t oldCap = expr->expr_struct.fields_cap;
          expr->expr_struct.fields_cap *= 2;
          struct Field *temp = arena_alloc(program->arena, expr->expr_struct.fields_cap * sizeof(struct Field));
          memcpy(temp, expr->expr_struct.fields, oldCap * sizeof(struct Field));
          expr->expr_struct.fields = temp;
        }

        struct Field field = {
          .line = tokens->token[*i].line,
          .column = tokens->token[*i].column,
          .name = CONSUME(IDENTIFIER).string,
          .expr = NULL
        };

        if (PEEK() == TOKEN_COLON) {
          CONSUME(TOKEN_COLON);
          field.expr = parseExpr(i, tokens, program);
        }

        expr->expr_struct.fields[expr->expr_struct.fields_len++] = field;
        if (PEEK() == TOKEN_COMMA) CONSUME(TOKEN_COMMA);
        else break;
      }
    }

    CONSUME(TOKEN_RBRACE);
    return expr;
  }

  else if (PEEK() == TOKEN_LBRACKET) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Array);
    CONSUME(TOKEN_LBRACKET);

    if (PEEK() != TOKEN_RBRACKET) {
      expr->expr_array.exprs_cap = 2;
      expr->expr_array.exprs = arena_alloc(program->arena, expr->expr_array.exprs_cap * sizeof(struct Expr *));

      while (1) {
        if (expr->expr_array.exprs_len == expr->expr_array.exprs_cap) {
          size_t oldCap = expr->expr_array.exprs_cap;
          expr->expr_array.exprs_cap *= 2;
          struct Expr **temp = arena_alloc(program->arena, expr->expr_array.exprs_cap * sizeof(struct Expr *));
          memcpy(temp, expr->expr_array.exprs, oldCap * sizeof(struct Expr *));
          expr->expr_array.exprs = temp;
        }

        expr->expr_array.exprs[expr->expr_array.exprs_len++] = parseExpr(i, tokens, program);
        if (PEEK() == TOKEN_COMMA) CONSUME(TOKEN_COMMA);
        else break;
      }
    }

    CONSUME(TOKEN_RBRACKET);
    return expr;
  }

  else if (PEEK() == TEMPLATE_START) {
    CONSUME(TEMPLATE_START);
    struct Expr *expr = newExpr(i, tokens, program, Expr_Template);
    expr->expr_template.parts = arena_alloc(program->arena, 2 * sizeof(struct Expr *));
    expr->expr_template.parts_cap = 2;
    expr->expr_template.parts_len = 1;
    if (PEEK() == TOKEN_LBRACE) CONSUME(TOKEN_LBRACE);
    expr->expr_template.parts[0] = parseExpr(i, tokens, program);

    int precision = 6;
    if (PEEK() == TOKEN_COLON) {
      CONSUME(TOKEN_COLON);
      CONSUME(TOKEN_DOT);
      precision = CONSUME(LITERAL_INTEGER).numInt;
    }
    if (PEEK() == TOKEN_RBRACE) CONSUME(TOKEN_RBRACE);

    while (PEEK() != TEMPLATE_END) {
      if (expr->expr_template.parts_len == expr->expr_template.parts_cap) {
        size_t oldCap = expr->expr_template.parts_cap;
        expr->expr_template.parts_cap *= 2;
        struct Expr **temp = arena_alloc(program->arena, expr->expr_template.parts_cap * sizeof(struct Expr *));
        memcpy(temp, expr->expr_template.parts, oldCap * sizeof(struct Expr *));
        expr->expr_template.parts = temp;
      }

      if (PEEK() == TOKEN_LBRACE) CONSUME(TOKEN_LBRACE);
      expr->expr_template.parts[expr->expr_template.parts_len++] = parseExpr(i, tokens, program);
      if (PEEK() == TOKEN_COLON) {
        CONSUME(TOKEN_COLON);
        CONSUME(TOKEN_DOT);
        precision = CONSUME(LITERAL_INTEGER).numInt;
      }
      if (PEEK() == TOKEN_RBRACE) CONSUME(TOKEN_RBRACE);
    }

    CONSUME(TEMPLATE_END);
    expr->expr_template.precision = precision;
    return expr;
  }

  else if (PEEK() == LITERAL_INTEGER || PEEK() == LITERAL_LONG || PEEK() == LITERAL_UINTEGER || PEEK() == LITERAL_ULONG ||
      PEEK() == LITERAL_FLOAT || PEEK() == LITERAL_DOUBLE || PEEK() == LITERAL_CHAR || PEEK() == LITERAL_STRING ||
      PEEK() == LITERAL_BOOLEAN) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Literal);
    expr->expr_literal.kind = PEEK();
    expr->expr_literal.literal = CONSUME(PEEK());
    return expr;
  }

  else if (PEEK() == TOKEN_THIS) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_This);
    CONSUME(TOKEN_THIS);
    if (PEEK() != TOKEN_DOT) return expr;
    CONSUME(TOKEN_DOT);
    expr->expr_this.str = CONSUME(IDENTIFIER).string;
    return expr;
  }

  else if (PEEK() == IDENTIFIER) {
    struct String str = CONSUME(IDENTIFIER).string;

    if (PEEK() == TOKEN_DOUBLE_COLON) {
      struct Expr *expr = newExpr(i, tokens, program, Expr_Namespace);
      expr->expr_namespace.parts = arena_alloc(program->arena, 2 * sizeof(struct String));
      expr->expr_namespace.parts_cap = 2;
      expr->expr_namespace.parts_len = 1;
      expr->expr_namespace.parts[0] = str;

      while (PEEK() == TOKEN_DOUBLE_COLON) {
        CONSUME(TOKEN_DOUBLE_COLON);
        if (expr->expr_namespace.parts_len == expr->expr_namespace.parts_cap) {
          size_t oldCap = expr->expr_namespace.parts_cap;
          expr->expr_namespace.parts_cap *= 2;
          struct String *temp = arena_alloc(program->arena, expr->expr_namespace.parts_cap * sizeof(struct String));
          memcpy(temp, expr->expr_namespace.parts, oldCap * sizeof(struct String));
          expr->expr_namespace.parts = temp;
        }
        expr->expr_namespace.parts[expr->expr_namespace.parts_len++] = CONSUME(IDENTIFIER).string;
      }

      return expr;
    }

    struct Expr *expr = newExpr(i, tokens, program, Expr_Identifier);
    expr->expr_identifier.name = str;
    return expr;
  }

  else if (PEEK() == TOKEN_SIZEOF) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Sizeof);
    CONSUME(TOKEN_SIZEOF);
    if (PEEK() == TOKEN_LPAREN) {
      CONSUME(TOKEN_LPAREN);
      expr->expr_sizeof = parseType(i, tokens, program);
      CONSUME(TOKEN_RPAREN);
    } else expr->expr_sizeof = parseType(i, tokens, program);
    return expr;
  }

  errorLang(program->filename, tokens->token[*i].line, tokens->token[*i].column, "expected expression");
}

void exprCall(int *i, struct Tokens *tokens, struct Program *program, struct Expr **expr) {
  struct Expr *temp = newExpr(i, tokens, program, Expr_Call);
  temp->expr_call.callee = *expr;
  CONSUME(TOKEN_LPAREN);

  if (PEEK() != TOKEN_RPAREN) {
    temp->expr_call.args_cap = 2;
    temp->expr_call.args = arena_alloc(program->arena, temp->expr_call.args_cap * sizeof(struct Expr *));

    while (1) {
      if (temp->expr_call.args_len == temp->expr_call.args_cap) {
        size_t oldCap = temp->expr_call.args_cap;
        temp->expr_call.args_cap *= 2;
        struct Expr **t = arena_alloc(program->arena, temp->expr_call.args_cap * sizeof(struct Expr *));
        memcpy(t, temp->expr_call.args, oldCap * sizeof(struct Expr *));
        temp->expr_call.args = t;
      }

      temp->expr_call.args[temp->expr_call.args_len++] = parseExpr(i, tokens, program);
      if (PEEK() == TOKEN_COMMA) CONSUME(TOKEN_COMMA);
      else break;
    }
  }

  CONSUME(TOKEN_RPAREN);
  *expr = temp;
}

void exprIndex(int *i, struct Tokens *tokens, struct Program *program, struct Expr **expr) {
  struct Expr *temp = newExpr(i, tokens, program, Expr_Index);
  temp->expr_index.base = *expr;
  CONSUME(TOKEN_LBRACKET);
  temp->expr_index.index = parseExpr(i, tokens, program);
  CONSUME(TOKEN_RBRACKET);
  *expr = temp;
}

void exprMember(int *i, struct Tokens *tokens, struct Program *program, struct Expr **expr) {
  struct Expr *temp = newExpr(i, tokens, program, Expr_Member);
  CONSUME(TOKEN_DOT);
  temp->expr_member.obj = *expr;
  temp->expr_member.member = exprPrimary(i, tokens, program);
  *expr = temp;
}

struct Expr *exprPostfix(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprPrimary(i, tokens, program);

  while (1) {
    if (PEEK() == TOKEN_LPAREN) exprCall(i, tokens, program, &expr);
    else if (PEEK() == TOKEN_LBRACKET) exprIndex(i, tokens, program, &expr);
    else if (PEEK() == TOKEN_DOT) exprMember(i, tokens, program, &expr);
    else break;
  }

  return expr;
}

struct Expr *exprUnary(int *i, struct Tokens *tokens, struct Program *program) {
  if (PEEK() == TOKEN_NOT || PEEK() == TOKEN_BIT_NOT || PEEK() == TOKEN_MINUS ||
      PEEK() == TOKEN_INCREMENT || PEEK() == TOKEN_DECREMENT || PEEK() == TOKEN_ASTERISK || PEEK() == TOKEN_BIT_AND) {
    struct Expr *expr = newExpr(i, tokens, program, Expr_Unary);
    expr->expr_unary.op = PEEK();
    expr->expr_unary.prefix = 1;
    CONSUME(PEEK());
    expr->expr_unary.arg = exprUnary(i, tokens, program);
    return expr;
  }

  struct Expr *expr = exprPostfix(i, tokens, program);

  if (PEEK() == TOKEN_INCREMENT || PEEK() == TOKEN_DECREMENT) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Unary);
    temp->expr_unary.arg = expr;
    temp->expr_unary.op = PEEK();
    temp->expr_unary.prefix = 0;
    CONSUME(PEEK());
    expr = temp;
  }
  
  return expr;
}

struct Expr *exprCast(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprUnary(i, tokens, program);

  if (PEEK() == TOKEN_AS) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Cast);
    temp->expr_cast.value = expr;
    CONSUME(TOKEN_AS);
    temp->expr_cast.type = exprType(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBinaryGreater(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprCast(i, tokens, program);

  while (PEEK() == TOKEN_ASTERISK || PEEK() == TOKEN_SLASH || PEEK() == TOKEN_MOD) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprCast(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBinaryLess(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBinaryGreater(i, tokens, program);

  while (PEEK() == TOKEN_PLUS || PEEK() == TOKEN_MINUS) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprBinaryGreater(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBitwiseShift(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBinaryLess(i, tokens, program);

  while (PEEK() == TOKEN_SHIFT_LEFT || PEEK() == TOKEN_SHIFT_RIGHT) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprBinaryLess(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBitwiseAND(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBitwiseShift(i, tokens, program);

  while (PEEK() == TOKEN_BIT_AND) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = TOKEN_BIT_AND;
    CONSUME(TOKEN_BIT_AND);
    temp->expr_binary.right = exprBitwiseShift(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBitwiseXOR(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBitwiseAND(i, tokens, program);

  while (PEEK() == TOKEN_BIT_XOR) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = TOKEN_BIT_XOR;
    CONSUME(TOKEN_BIT_XOR);
    temp->expr_binary.right = exprBitwiseAND(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprBitwiseOR(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBitwiseXOR(i, tokens, program);

  while (PEEK() == TOKEN_BIT_OR) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Binary);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = TOKEN_BIT_OR;
    CONSUME(TOKEN_BIT_OR);
    temp->expr_binary.right = exprBitwiseXOR(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprCompareInequality(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprBitwiseOR(i, tokens, program);

  while (PEEK() == TOKEN_GT || PEEK() == TOKEN_GE || PEEK() == TOKEN_LT || PEEK() == TOKEN_LE) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Compare);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprBitwiseOR(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprCompareEquality(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprCompareInequality(i, tokens, program);

  while (PEEK() == TOKEN_EQ || PEEK() == TOKEN_NE) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Compare);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprCompareInequality(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprLogicalAND(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprCompareEquality(i, tokens, program);

  while (PEEK() == TOKEN_AND) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Logical);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = TOKEN_AND;
    CONSUME(TOKEN_AND);
    temp->expr_binary.right = exprCompareEquality(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprLogicalOR(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprLogicalAND(i, tokens, program);

  while (PEEK() == TOKEN_OR) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Logical);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = TOKEN_OR;
    CONSUME(TOKEN_OR);
    temp->expr_binary.right = exprLogicalAND(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprTernary(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprLogicalOR(i, tokens, program);

  if (PEEK() == TOKEN_QUESTION) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Ternary);
    temp->expr_ternary.condition = expr;
    CONSUME(TOKEN_QUESTION);
    temp->expr_ternary.left = exprTernary(i, tokens, program);
    CONSUME(TOKEN_COLON);
    temp->expr_ternary.right = exprTernary(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *exprAssign(int *i, struct Tokens *tokens, struct Program *program) {
  struct Expr *expr = exprTernary(i, tokens, program);

  if (PEEK() == TOKEN_ASSIGN
#define X(name, str) || PEEK() == name
      ASSIGNMENTS
#undef X
      ) {
    struct Expr *temp = newExpr(i, tokens, program, Expr_Assign);
    temp->expr_binary.left = expr;
    temp->expr_binary.op = PEEK();
    CONSUME(PEEK());
    temp->expr_binary.right = exprAssign(i, tokens, program);
    expr = temp;
  }

  return expr;
}

struct Expr *parseExpr(int *i, struct Tokens *tokens, struct Program *program) {
  return exprAssign(i, tokens, program);
}
