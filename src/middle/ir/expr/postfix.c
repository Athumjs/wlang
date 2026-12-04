#include "expr.h"
#include <string.h>

struct IRExpr irMember(struct Expr *expr, struct MIRContext *ctx) {
  if (expr->expr_member.obj->type->kind != Type_Slice && expr->expr_member.member->expr_identifier.symbol->kind == Symbol_EnumValue)
    return irExpr(expr->expr_member.member->expr_identifier.symbol->symbol_enumvalue.expr, ctx);

  struct IRExpr expr_o = irExpr(expr->expr_member.obj, ctx);
  ctx->block = expr_o.block;

  struct IRInstruction *inst = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
  struct Type *type = expr->expr_member.obj->type;
  if (type->kind == Type_Pointer) type = type->type_pointer.base;
  inst->elem_type = resolveTypeIR(ctx->module, type, ctx->arena);
  inst->operands[inst->operands_len++] = expr_o.operand;

  inst->operands[inst->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = 0
    }
  };

  int index = 0;

  if (expr->expr_member.obj->type->kind == Type_Slice) {
    struct String *str = &expr->expr_member.member->expr_identifier.name;
    index = memcmp(str->start, "len", 3) == 0 ? 1 : 0;
  } else index = expr->expr_member.member->expr_identifier.symbol->index;

  inst->operands[inst->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = index
    }
  };

  if (expr->type->kind == Type_Array || expr->type->kind == Type_Named || expr->type->kind == Type_Slice) {
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = inst->vl
      }
    };
  }

  struct IRInstruction *load = newInst(OPCODE_LOAD, expr->type, 1, 1, ctx->block, ctx);
  addOperandRef(2, inst->vl, inst->type, load);

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = load->vl
    }
  };
}

struct IRExpr irIndex(struct Expr *expr, struct MIRContext *ctx) {
  struct IRExpr expr_b = irExpr(expr->expr_index.base, ctx);
  ctx->block = expr_b.block;

  struct IRExpr expr_i = irExpr(expr->expr_index.index, ctx);
  ctx->block = expr_i.block;
  uint8_t is_ptr = expr->expr_index.base->type->kind == Type_Pointer;
  uint8_t is_slice = expr->expr_index.base->type->kind == Type_Slice;
  struct IRInstruction *inst = newInst(OPCODE_GEP, NULL, 1, is_ptr ? 2 : 3, ctx->block, ctx);

  if (is_ptr) {
    inst->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
    inst->operands[inst->operands_len++] = expr_b.operand;
    inst->operands[inst->operands_len++] = expr_i.operand;
  } else if (is_slice) {
    inst->elem_type = resolveTypeIR(ctx->module, expr->expr_index.base->type, ctx->arena);
    inst->operands[inst->operands_len++] = expr_b.operand;

    inst->operands[inst->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    inst->operands[inst->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    struct IRInstruction *load = newInst(OPCODE_LOAD, NULL, 1, 1, ctx->block, ctx);
    addOperandRef(2, inst->vl, inst->type, load);

    struct IRInstruction *gep = newInst(OPCODE_GEP, NULL, 1, 2, ctx->block, ctx);
    gep->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
    addOperandRef(2, load->vl, load->type, gep);
    gep->operands[gep->operands_len++] = expr_i.operand;
    inst = gep;
  } else {
    inst->elem_type = resolveTypeIR(ctx->module, expr->expr_index.base->type, ctx->arena);
    inst->operands[inst->operands_len++] = expr_b.operand;

    inst->operands[inst->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    inst->operands[inst->operands_len++] = expr_i.operand;
  }

  if (expr->type->kind == Type_Array || expr->type->kind == Type_Named || expr->type->kind == Type_Slice) {
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = inst->vl
      }
    };
  }
 
  struct IRInstruction *load = newInst(OPCODE_LOAD, expr->type, 1, 1, ctx->block, ctx);
  addOperandRef(2, inst->vl, inst->type, load);

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = load->vl
    }
  };
}

struct IRExpr irCall(struct Expr *expr, struct MIRContext *ctx) {
  struct IROperand operand = (struct IROperand){
    .kind = Operand_Call,
    .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
    .call = (struct IRCall){
      .operand = arena_alloc(ctx->arena, sizeof(struct IROperand)),
      .args = NULL,
      .args_len = 0,
      .is_extern = expr->expr_call.is_extern
    }
  };

  struct IRInstruction *ret = NULL;

  if (expr->expr_call.callee->kind == Expr_Member) {
    *operand.call.operand = (struct IROperand){
      .kind = Operand_String,
      .op_type = resolveTypeIR(ctx->module, expr->expr_call.callee->expr_member.member->expr_identifier.symbol->type, ctx->arena),
      .string = &expr->expr_call.callee->expr_member.member->expr_identifier.symbol->name
    };

    struct Expr *obj = expr->expr_call.callee->expr_member.obj;
    struct Symbol *symbol = (obj->kind == Expr_Namespace) ? obj->expr_namespace.symbol : obj->expr_identifier.symbol;
    uint8_t has_sret = operand.op_type.kind == IRTYPEK_STRUCT && symbol->kind != Symbol_Struct;
    operand.call.args = arena_alloc(ctx->arena, (expr->expr_call.args_len + 1 + (has_sret ? 1 : 0)) * sizeof(struct IROperand));
    operand.call.args_len++;

    struct IRInstruction *inst = NULL;

    if (symbol->kind == Symbol_Struct) {
      inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
      inst->elem_type = resolveTypeIR(ctx->module, symbol->type, ctx->arena);
      ret = inst;
    } else if (symbol->needAlloca) {
      inst = getInst(ctx->func, symbol->index);
    } else {
      struct IRDef *def = readVariable(ctx->func->ssa, &expr->expr_call.callee->expr_member.obj->expr_identifier.name, resolveTypeIR(ctx->module, expr->expr_call.callee->expr_member.obj->expr_identifier.symbol->type, ctx->arena), ctx->block, ctx->arena);
      inst = getInst(ctx->func, def->vl);
    }

    operand.call.args[0] = (struct IROperand){
      .kind = Operand_Register,
      .op_type = inst->type,
      .ref = inst->vl
    };
    if (ret == NULL && operand.op_type.kind == IRTYPEK_STRUCT) {
      ret = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
      ret->elem_type = operand.op_type;
      operand.call.args[operand.call.args_len++] = (struct IROperand){
        .kind = Operand_Register,
        .op_type = IRTYPE_PTR,
        .ref = ret->vl
      };
    }
  } else if (expr->expr_call.callee->kind == Expr_This) {
    struct Symbol *member = hashmap_get(expr->expr_call.callee->expr_this.symbol->symbol_struct.public, &expr->expr_call.callee->expr_this.str);
    if (member == NULL) member = hashmap_get(expr->expr_call.callee->expr_this.symbol->symbol_struct.private, &expr->expr_call.callee->expr_this.str);
    *operand.call.operand = (struct IROperand){
      .kind = Operand_String,
      .op_type = resolveTypeIR(ctx->module, member->type, ctx->arena),
      .string = &member->name
    };

    uint8_t has_sret = operand.op_type.kind == IRTYPEK_STRUCT;
    operand.call.args = arena_alloc(ctx->arena, (expr->expr_call.args_len + 1 + (has_sret ? 1 : 0)) * sizeof(struct IROperand));
    operand.call.args_len++;

    operand.call.args[0] = (struct IROperand){
      .kind = Operand_Register,
      .op_type = ctx->func->params[0].type,
      .ref = ctx->func->params[0].vl
    };
    if (has_sret) {
      ret = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
      ret->elem_type = operand.op_type;
      operand.call.args[operand.call.args_len++] = (struct IROperand){
        .kind = Operand_Register,
        .op_type = IRTYPE_PTR,
        .ref = ret->vl
      };
    }
  } else {
    struct IRExpr expr_c = irExpr(expr->expr_call.callee, ctx);
    ctx->block = expr_c.block;
    *operand.call.operand = expr_c.operand;
    uint8_t has_sret = operand.op_type.kind == IRTYPEK_STRUCT;
    operand.call.args = arena_alloc(ctx->arena, (expr->expr_call.args_len + (has_sret ? 1 : 0)) * sizeof(struct IROperand));
    if (has_sret) {
      ret = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
      ret->elem_type = operand.op_type;
      operand.call.args[operand.call.args_len++] = (struct IROperand){
        .kind = Operand_Register,
        .op_type = IRTYPE_PTR,
        .ref = ret->vl
      };
    }
  }

  for (int i = 0; i < expr->expr_call.args_len; i++) {
    struct IRExpr expr_a = irExpr(expr->expr_call.args[i], ctx);
    ctx->block = expr_a.block;
    struct Type *type = expr->expr_call.callee->type->type_function.params[i];
    operand.call.args[operand.call.args_len++] = expr_a.operand;
  }

  if (cmpTP(expr->type, Primitive_Void)) {
    struct IRInstruction *inst = newInst(OPCODE_CALL, expr->type, 0, 1, ctx->block, ctx);
    inst->operands[inst->operands_len++] = operand;
    return (struct IRExpr){0};
  }

  struct IRInstruction *inst = newInst(OPCODE_CALL, expr->type, 1, 1, ctx->block, ctx);
  inst->operands[inst->operands_len++] = operand;

  if (ret != NULL) {
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = ret->vl
      }
    };
  }

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}
