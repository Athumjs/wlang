#include "expr.h"
#include <utils/numeric.h>

struct IRExpr irAssign(struct Expr *expr, struct MIRContext *ctx) {
  if (expr->expr_binary.op == TOKEN_ASSIGN) {
    struct IRExpr expr_r = irExpr(expr->expr_binary.right, ctx); 
    ctx->block = expr_r.block;

    if (expr->expr_binary.left->kind != Expr_Identifier) {
      struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
      ctx->block = expr_l.block;

      if (ctx->block->instructions[ctx->block->instructions_len - 1].opcode == OPCODE_LOAD) {
        (*ctx->block->reg)--;
        expr_l.operand.ref = ctx->block->instructions[ctx->block->instructions_len - 1].operands[0].ref;
        ctx->block->instructions_len--;
      }

      if (expr->expr_binary.left->type->kind == Type_Slice || expr->expr_binary.left->type->kind == Type_Named) {
        struct IRType type = resolveTypeIR(ctx->module, expr->expr_binary.left->type, ctx->arena);
        emitCopyAggregate(&expr_r.operand, expr_l.operand.ref, &type, ctx);
      } else {
		    struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
		    inst->operands[inst->operands_len++] = expr_r.operand;
        inst->operands[inst->operands_len++] = expr_l.operand;
      }
    }
    
    else if (expr->expr_binary.left->expr_identifier.symbol->isGlobal) {
		  struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
		  inst->operands[inst->operands_len++] = expr_r.operand;
      struct IRGlobal *global = &ctx->module->globals[expr->expr_binary.left->expr_identifier.symbol->index];
      addOperandGlobal(global->name, global->type, inst);
		} else if (expr->expr_binary.left->expr_identifier.symbol->needAlloca) {
      struct IRInstruction *d_inst = getInst(ctx->func, expr->expr_binary.left->expr_identifier.symbol->index);
      struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
      inst->operands[inst->operands_len++] = expr_r.operand;
      addOperandRef(2, d_inst->vl, d_inst->elem_type, inst);
      return (struct IRExpr){0};
    } else {
      struct IRDef *def = readVariable(ctx->func->ssa, &expr->expr_binary.left->expr_identifier.name, resolveTypeIR(ctx->module, expr->expr_binary.left->expr_identifier.symbol->type, ctx->arena), ctx->block, ctx->arena);
      struct IRInstruction *d_inst = getInst(ctx->func, def->vl);

      if (!def->isParam && d_inst->opcode == OPCODE_ALLOCA) {
        if (expr->expr_binary.left->type->kind == Type_Slice || expr->expr_binary.left->type->kind == Type_Named) {
          struct IRType type = resolveTypeIR(ctx->module, expr->expr_binary.left->type, ctx->arena);
          emitCopyAggregate(&expr_r.operand, d_inst->vl, &type, ctx);
        } else {
          struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
          inst->operands[inst->operands_len++] = expr_r.operand;
          addOperandRef(2, d_inst->vl, d_inst->elem_type, inst);
        }

        return (struct IRExpr){0};
      }

			if (expr->expr_binary.right->kind == Expr_Literal) {
			  struct IRInstruction *inst = newInst(OPCODE_CONST, expr->type, 1, 1, ctx->block, ctx);
			  inst->operands[inst->operands_len++] = expr_r.operand;
        expr_r.operand.ref = inst->vl;
			}
			
      setCurrentDef(ctx->func->ssa, &expr->expr_binary.left->expr_identifier.name, 0, expr_r.operand.ref, expr_r.operand.op_type, ctx->block, ctx->arena);
		}

    return (struct IRExpr){0};
  }
  
  struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
  ctx->block = expr_l.block;

  if (expr->expr_binary.op == TOKEN_MINUS_ASSIGN)
    expr->expr_binary.op = TOKEN_MINUS;
  else if (expr->expr_binary.op == TOKEN_ASTERISK_ASSIGN)
    expr->expr_binary.op = TOKEN_ASTERISK;
  else if (expr->expr_binary.op == TOKEN_SLASH_ASSIGN)
    expr->expr_binary.op = TOKEN_SLASH;
  else if (expr->expr_binary.op == TOKEN_MOD_ASSIGN)
    expr->expr_binary.op = TOKEN_MOD;
  else if (expr->expr_binary.op == TOKEN_BIT_AND_ASSIGN)
    expr->expr_binary.op = TOKEN_BIT_AND;
  else if (expr->expr_binary.op == TOKEN_BIT_XOR_ASSIGN)
    expr->expr_binary.op = TOKEN_BIT_XOR;
  else if (expr->expr_binary.op == TOKEN_BIT_OR_ASSIGN)
    expr->expr_binary.op = TOKEN_BIT_OR;

  expr->kind = Expr_Binary;
  struct IRExpr expr_r = irExpr(expr, ctx);
  ctx->block = expr_r.block;
  expr->kind = Expr_Assign;

  if (expr->expr_binary.left->kind != Expr_Identifier) {
    struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
    ctx->block = expr_l.block;

    if (ctx->block->instructions[ctx->block->instructions_len - 1].opcode == OPCODE_LOAD) {
      (*ctx->block->reg)--;
      expr_l.operand.ref = ctx->block->instructions[ctx->block->instructions_len - 1].operands[0].ref;
      ctx->block->instructions_len--;
    }

	  struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
	  inst->operands[inst->operands_len++] = expr_r.operand;
    inst->operands[inst->operands_len++] = expr_l.operand;
  }

  else if (expr->expr_binary.left->expr_identifier.symbol->isGlobal) {
		struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
		inst->operands[inst->operands_len++] = expr_r.operand;
		expr_l.operand.kind = Operand_Global;
		inst->operands[inst->operands_len++] = expr_l.operand;
		expr_l.operand.kind = Operand_Register;
  }

  else if (expr->expr_binary.left->expr_identifier.symbol->needAlloca) {
		struct IRInstruction *inst = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
		inst->operands[inst->operands_len++] = expr_r.operand;
		inst->operands[inst->operands_len++] = expr_l.operand;
  }

  else
    setCurrentDef(ctx->func->ssa, &expr->expr_binary.left->expr_identifier.name, 0, expr_r.operand.ref, expr_r.operand.op_type, ctx->block, ctx->arena);

  return (struct IRExpr){0};
}

struct IRExpr getRegister(struct IRExpr *irexpr, struct IRBasicBlock *block, struct MIRContext *ctx) {
  if (irexpr->operand.kind == Operand_Register)
    return *irexpr;

  struct IRInstruction *inst = newInst(OPCODE_CONST, NULL, 1, 1, block, ctx);
  inst->type = irexpr->operand.op_type;
  inst->operands[inst->operands_len++] = irexpr->operand;

  return (struct IRExpr){
    .block = block,
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .op_type = irexpr->operand.op_type,
      .ref = inst->vl
    }
  };
}

struct IRExpr irTernary(struct Expr *expr, struct MIRContext *ctx) {
  struct IRExpr expr_c = irExpr(expr->expr_ternary.condition, ctx);
  ctx->block = expr_c.block;

  int64_t vl = -1;

  if (expr->type->kind == Type_Named || expr->type->kind == Type_Slice) {
    struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
    inst->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
    vl = inst->vl;
  }

  struct IRInstruction *inst = newInst(OPCODE_BR, NULL, 0, 3, ctx->block, ctx);
  inst->operands[inst->operands_len++] = expr_c.operand;

  int64_t tBlock = newBlock(ctx->func, ctx->arena);
  int64_t fBlock = newBlock(ctx->func, ctx->arena);
  int64_t mBlock = newBlock(ctx->func, ctx->arena);

  addOperandRef(1, tBlock, IRTYPE_NULL, inst);
  addOperandRef(1, fBlock, IRTYPE_NULL, inst);

  struct IRBasicBlock *trueBlock = ctx->func->blocks[tBlock];
  struct IRBasicBlock *falseBlock = ctx->func->blocks[fBlock];
  struct IRBasicBlock *mergeBlock = ctx->func->blocks[mBlock];

  addPrevBlock(ctx->block, trueBlock, ctx->arena);
  addPrevBlock(ctx->block, falseBlock, ctx->arena);
  sealBlock(ctx->func->ssa, trueBlock, ctx->arena);
  sealBlock(ctx->func->ssa, falseBlock, ctx->arena);

  ctx->block = trueBlock;
  struct IRExpr expr_l = irExpr(expr->expr_ternary.left, ctx);
  trueBlock = expr_l.block;

  ctx->block = falseBlock;
  struct IRExpr expr_r = irExpr(expr->expr_ternary.right, ctx);
  falseBlock = expr_r.block;
  ctx->block = expr_c.block;
  ctx->block->term = 1;

  if (vl != -1) {
    struct IRType type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
    ctx->block = trueBlock;
    emitCopyAggregate(&expr_l.operand, vl, &type, ctx);
    ctx->block = falseBlock;
    emitCopyAggregate(&expr_r.operand, vl, &type, ctx);
    ctx->block = expr_c.block;
  } else {
    expr_l = getRegister(&expr_l, trueBlock, ctx);
    expr_r = getRegister(&expr_r, falseBlock, ctx);
  }

  if (!trueBlock->term) {
    struct IRInstruction *jmp = newInst(OPCODE_JMP, NULL, 0, 1, ctx->func->blocks[trueBlock->index], ctx);
    addOperandRef(1, mBlock, IRTYPE_NULL, jmp);
    trueBlock->term = 1;
  }

  if (!falseBlock->term) {
    struct IRInstruction *jmp = newInst(OPCODE_JMP, NULL, 0, 1, ctx->func->blocks[falseBlock->index], ctx);
    addOperandRef(1, mBlock, IRTYPE_NULL, jmp);
    falseBlock->term = 1;
  }

  addPrevBlock(trueBlock, mergeBlock, ctx->arena);
  addPrevBlock(falseBlock, mergeBlock, ctx->arena);
  sealBlock(ctx->func->ssa, mergeBlock, ctx->arena);

  if (vl == -1) {
    struct IRInstruction *phi = newInst(OPCODE_PHI, expr->type, 1, mergeBlock->prevs_len, mergeBlock, ctx);
    addOperandPhi(expr_l.operand.ref, expr_l.operand.op_type, expr_l.block, phi);
    addOperandPhi(expr_r.operand.ref, expr_r.operand.op_type, expr_r.block, phi);
    vl = phi->vl;
  }

  ctx->block = mergeBlock;
  return (struct IRExpr){
    .block = mergeBlock,
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
      .ref = vl
    }
  };
}

struct IRExpr irLogical(struct Expr *expr, struct MIRContext *ctx) {
  struct IRExpr irexpr = {0};
  struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
  ctx->block = expr_l.block;

  struct IRInstruction *value = newInst(OPCODE_CONST, expr->type, 1, 1, ctx->block, ctx);
  value->operands[value->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
      .constant = (struct IRValue){
        .kind = Value_Int
      }
  };

  struct IRInstruction *inst = newInst(OPCODE_BR, NULL, 0, 3, ctx->block, ctx);
  inst->operands[inst->operands_len++] = expr_l.operand;
  ctx->block->term = 1;

  int64_t nBlock = newBlock(ctx->func, ctx->arena);
  int64_t mBlock = newBlock(ctx->func, ctx->arena);

  struct IRBasicBlock *newBlock = ctx->func->blocks[nBlock];
  struct IRBasicBlock *mergeBlock = ctx->func->blocks[mBlock];
  addPrevBlock(ctx->block, newBlock, ctx->arena);
  sealBlock(ctx->func->ssa, newBlock, ctx->arena);
  addPrevBlock(ctx->block, mergeBlock, ctx->arena);

  if (expr->expr_binary.op == TOKEN_AND) {
    addOperandRef(1, nBlock, IRTYPE_NULL, inst);
    addOperandRef(1, mBlock, IRTYPE_NULL, inst);
  } else {
    addOperandRef(1, mBlock, IRTYPE_NULL, inst);
    addOperandRef(1, nBlock, IRTYPE_NULL, inst);
  }

  struct IRBasicBlock *block = ctx->block;
  ctx->block = newBlock;
  struct IRExpr expr_r = irExpr(expr->expr_binary.right, ctx);
  ctx->block = block;
  newBlock = expr_r.block;
  addPrevBlock(newBlock, mergeBlock, ctx->arena);
  sealBlock(ctx->func->ssa, mergeBlock, ctx->arena);

  struct IRInstruction *jmp = newInst(OPCODE_JMP, NULL, 0, 1, newBlock, ctx);
  addOperandRef(1, mBlock, IRTYPE_NULL, jmp);
  newBlock->term = 1; 

  if (expr->expr_binary.op == TOKEN_AND)
    value->operands[value->operands_len - 1].constant.i = 0;
  else value->operands[value->operands_len - 1].constant.i = 1;

  struct IRInstruction *phi = newInst(OPCODE_PHI, expr->type, 1, mergeBlock->prevs_len, mergeBlock, ctx);
  addOperandPhi(value->vl, value->type, block, phi);
  addOperandPhi(expr_r.operand.ref, expr_r.operand.op_type, newBlock, phi);

  irexpr.operand = (struct IROperand){
    .kind = Operand_Register,
    .ref = phi->vl
  };
  irexpr.block = mergeBlock;
  return irexpr;
}

struct IRExpr irCompare(struct Expr *expr, struct MIRContext *ctx) {
  struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
  ctx->block = expr_l.block;
  struct IRExpr expr_r = irExpr(expr->expr_binary.right, ctx);
  ctx->block = expr_r.block;
  struct IRInstruction *inst = newInst(OPCODE_ICMP, expr->type, 1, 3, ctx->block, ctx);

  if (isFloating(expr->expr_binary.left->type)) {
    inst->opcode = OPCODE_FCMP;
    enum IRFCMP opc = FCMP_OEq;

    if (expr->expr_binary.op == TOKEN_NE)
      opc = FCMP_ONe;

    if (expr->expr_binary.op == TOKEN_GT)
      opc = FCMP_OGt;
    else if (expr->expr_binary.op == TOKEN_GE)
      opc = FCMP_OGe;
    else if (expr->expr_binary.op == TOKEN_LT)
      opc = FCMP_OLt;
    else if (expr->expr_binary.op == TOKEN_LE)
      opc = FCMP_OLe;

    addOperandFCmp(opc, resolveTypeIR(ctx->module, expr->type, ctx->arena), inst);
  }

  else {
    enum IRICMP opc = ICMP_Eq;

    if (expr->expr_binary.op == TOKEN_NE)
      opc = ICMP_Ne;

    else if (isSignedInteger(expr->expr_binary.left->type)) {
      if (expr->expr_binary.op == TOKEN_GT)
        opc = ICMP_SGt;
      else if (expr->expr_binary.op == TOKEN_GE)
        opc = ICMP_SGe;
      else if (expr->expr_binary.op == TOKEN_LT)
        opc = ICMP_SLt;
      else if (expr->expr_binary.op == TOKEN_LE)
        opc = ICMP_SLe;
    }

    else {
      if (expr->expr_binary.op == TOKEN_GT)
        opc = ICMP_UGt;
      else if (expr->expr_binary.op == TOKEN_GE)
        opc = ICMP_UGe;
      else if (expr->expr_binary.op == TOKEN_LT)
        opc = ICMP_ULt;
      else if (expr->expr_binary.op == TOKEN_LE)
        opc = ICMP_ULe;
    }

    addOperandICmp(opc, resolveTypeIR(ctx->module, expr->type, ctx->arena), inst);
  }

  inst->operands[inst->operands_len++] = expr_l.operand;
  inst->operands[inst->operands_len++] = expr_r.operand;
  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}

struct IRExpr irBinary(struct Expr *expr, struct MIRContext *ctx) {
  enum IROpcode opc = OPCODE_ADD;

  if (expr->expr_binary.op == TOKEN_BIT_AND)
    opc = OPCODE_BIT_AND;
  else if (expr->expr_binary.op == TOKEN_BIT_XOR)
    opc = OPCODE_BIT_XOR;
  else if (expr->expr_binary.op == TOKEN_BIT_OR)
    opc = OPCODE_BIT_OR;
  else if (expr->expr_binary.op == TOKEN_SHIFT_LEFT)
    opc = OPCODE_BIT_SHL;

  else {
    if (isFloating(expr->type)) {
      if (expr->expr_binary.op == TOKEN_PLUS)
        opc = OPCODE_FADD;
      else if (expr->expr_binary.op == TOKEN_MINUS)
        opc = OPCODE_FSUB;
      else if (expr->expr_binary.op == TOKEN_ASTERISK)
        opc = OPCODE_FMUL;
      else if (expr->expr_binary.op == TOKEN_SLASH)
        opc = OPCODE_FDIV;
      else if (expr->expr_binary.op == TOKEN_MOD)
        opc = OPCODE_FREM;
    }

    else {
      if (expr->expr_binary.op == TOKEN_MINUS)
        opc = OPCODE_SUB;
      else if (expr->expr_binary.op == TOKEN_ASTERISK)
        opc = OPCODE_MUL;

      else if (isSignedInteger(expr->type)) {
        if (expr->expr_binary.op == TOKEN_SLASH)
          opc = OPCODE_SDIV;
        else if (expr->expr_binary.op == TOKEN_MOD)
          opc = OPCODE_SREM;
        else if (expr->expr_binary.op == TOKEN_SHIFT_RIGHT)
          opc = OPCODE_BIT_ASHR;
      }

      else {
        if (expr->expr_binary.op == TOKEN_SLASH)
          opc = OPCODE_UDIV;
        else if (expr->expr_binary.op == TOKEN_MOD)
          opc = OPCODE_UREM;
        else if (expr->expr_binary.op == TOKEN_SHIFT_RIGHT)
          opc = OPCODE_BIT_LSHR;
      }
    }
  }

  struct IRExpr expr_l = irExpr(expr->expr_binary.left, ctx);
  ctx->block = expr_l.block;
  struct IRExpr expr_r = irExpr(expr->expr_binary.right, ctx);
  ctx->block = expr_r.block;
  struct IRInstruction *inst = newInst(opc, expr->type, 1, 2, ctx->block, ctx);
  inst->operands[inst->operands_len++] = expr_l.operand;
  inst->operands[inst->operands_len++] = expr_r.operand;

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}
