#include "expr.h"
#include <utils/numeric.h>

struct IRExpr irCast(struct Expr *expr, struct MIRContext *ctx) {
  if (cmpTT(expr->expr_cast.type, expr->expr_cast.value->type) && expr->expr_cast.type->kind == Type_Slice)
    return irExpr(expr->expr_cast.value, ctx);

  if (expr->expr_cast.type->kind == Type_Slice && expr->expr_cast.value->type->kind == Type_Array) {
    struct IRExpr expr_o = irExpr(expr->expr_cast.value, ctx);
    ctx->block = expr_o.block;
    buildSlice(&expr_o.operand, expr->expr_cast.value->type, ctx);
    return expr_o;
  }

  enum IROpcode opc = OPCODE_TRUNC;

  if (isFloating(expr->expr_cast.type)) {
    if (isFloating(expr->expr_cast.value->type)) {
      if (rankType(expr->expr_cast.value->type) > rankType(expr->expr_cast.type))
        opc = OPCODE_FPTRUNC;
      else opc = OPCODE_FPEXT;
    }

    else if (isUnsignedInteger(expr->expr_cast.value->type))
      opc = OPCODE_UI2FP;
    else opc = OPCODE_SI2FP;
  }

  else if (isFloating(expr->expr_cast.value->type)) {
    if (isUnsignedInteger(expr->expr_cast.type))
      opc = OPCODE_FP2UI;
    else opc = OPCODE_FP2SI;
  }

  else if (expr->expr_cast.value->type->kind == Type_Pointer && isInteger(expr->expr_cast.type))
    opc = OPCODE_PTR2INT;
  else if (expr->expr_cast.type->kind == Type_Pointer && isSignedInteger(expr->expr_cast.value->type))
    opc = OPCODE_SI2PTR;
  else if (expr->expr_cast.type->kind == Type_Pointer && isUnsignedInteger(expr->expr_cast.value->type))
    opc = OPCODE_UI2PTR;

  else if (isInteger(expr->expr_cast.type) && (isInteger(expr->expr_cast.value->type) || cmpTP(expr->expr_cast.value->type, Primitive_Char))) {
    int rank_src = rankType(expr->expr_cast.value->type);
    int rank_dst = rankType(expr->expr_cast.type);

    if (rank_src < rank_dst) {
      if (isUnsignedInteger(expr->expr_cast.value->type))
        opc = OPCODE_ZEXT;
      else opc = OPCODE_SEXT;
    }
  }

  struct IRExpr expr_o = irExpr(expr->expr_cast.value, ctx);
  ctx->block = expr_o.block;
  struct IRInstruction *inst = newInst(opc, expr->expr_cast.type, 1, 2, ctx->block, ctx);
  inst->operands[inst->operands_len++] = expr_o.operand;
  addOperandType(expr->expr_cast.type, inst, ctx);

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}

struct IRExpr irUnary(struct Expr *expr, struct MIRContext *ctx) {
  struct IRExpr expr_o = irExpr(expr->expr_unary.arg, ctx);
  ctx->block = expr_o.block;

  if (expr->expr_unary.op == TOKEN_NOT || expr->expr_unary.op == TOKEN_BIT_NOT) {
    struct IRInstruction *inst = newInst(OPCODE_BIT_XOR, expr->type, 1, 2, ctx->block, ctx);
    inst->operands[inst->operands_len++] = expr_o.operand;
    inst->operands[inst->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = expr->expr_unary.op == TOKEN_NOT ? 1 : -1
      }
    };

    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = inst->vl
      }
    };
  }

  else if (expr->expr_unary.op == TOKEN_ASTERISK) {
    struct IRInstruction *inst = newInst(OPCODE_LOAD, expr->type, 1, 1, ctx->block, ctx);
    inst->operands[inst->operands_len++] = expr_o.operand;

    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = inst->vl
      }
    };
  }

  else if (expr->expr_unary.op == TOKEN_BIT_AND) {
    if (ctx->block->instructions[ctx->block->instructions_len - 1].opcode == OPCODE_LOAD) {
      (*ctx->block->reg)--;
      expr_o.operand.ref = ctx->block->instructions[ctx->block->instructions_len - 1].operands[0].ref;
      ctx->block->instructions_len--;
    }
  }

  else if (expr->expr_unary.op == TOKEN_MINUS) {
    struct IRInstruction *inst = newInst(isFloating(expr->expr_unary.arg->type) ? OPCODE_FSUB : OPCODE_SUB, expr->type, 1, 2, ctx->block, ctx);
    if (inst->opcode == OPCODE_SUB) {
      inst->operands[inst->operands_len++] = (struct IROperand){
        .kind = Operand_Constant,
        .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
        .constant = (struct IRValue){
          .kind = Value_Int,
          .i = 0
        }
      };
    } else {
      inst->operands[inst->operands_len++] = (struct IROperand){
        .kind = Operand_Constant,
        .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
        .constant = (struct IRValue){
          .kind = Value_Float,
          .f = 0
        }
      };
    }
    inst->operands[inst->operands_len++] = expr_o.operand;
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = inst->vl
      }
    };
  }

  else if (expr->expr_unary.op == TOKEN_INCREMENT || expr->expr_unary.op == TOKEN_DECREMENT) {
    struct IROperand addr = {0};

    if (ctx->block->instructions[ctx->block->instructions_len - 1].opcode == OPCODE_LOAD)
      addr = ctx->block->instructions[ctx->block->instructions_len - 1].operands[0];

    struct IRInstruction *inst = newInst(expr->expr_unary.op == TOKEN_INCREMENT ? OPCODE_ADD : OPCODE_SUB, expr->type, 1, 2, ctx->block, ctx);
    inst->operands[inst->operands_len++] = expr_o.operand;
    inst->operands[inst->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 1
      }
    };

    struct IROperand res = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    };

    if (expr->expr_unary.arg->kind != Expr_Identifier) {
	    struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
      store->operands[store->operands_len++] = res;
      store->operands[store->operands_len++] = addr;
      return (struct IRExpr){
        .operand = expr->expr_unary.prefix ? res : expr_o.operand
      };
    }

    if (!expr->expr_unary.prefix) {
      struct IRDef *def = readVariable(ctx->func->ssa, &expr->expr_unary.arg->expr_identifier.name, resolveTypeIR(ctx->module, expr->expr_unary.arg->expr_identifier.symbol->type, ctx->arena), ctx->block, ctx->arena);
      res.ref = def->vl;
    }

    if (expr->expr_unary.arg->expr_identifier.symbol->isGlobal) {
      struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
      store->operands[store->operands_len++] = res;
      expr_o.operand.kind = Operand_Global;
      store->operands[store->operands_len++] = expr_o.operand;
      expr_o.operand.kind = Operand_Register;
      return (struct IRExpr){0};
    } else setCurrentDef(ctx->func->ssa, &expr->expr_unary.arg->expr_identifier.name, 0, inst->vl, inst->type, ctx->block, ctx->arena);

    return (struct IRExpr){
      .operand = res
    };
  }

  return (struct IRExpr){
    .operand = expr_o.operand
  };
}
