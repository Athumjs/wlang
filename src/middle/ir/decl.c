#include "ir.h"

void irVarLocal(struct Decl *decl, struct MIRContext *ctx) {
  for (int i = 0; i < decl->decl_variable.vars_len; i++) {
    struct Var *var = &decl->decl_variable.vars[i];

    if (var->expr != NULL) {
      struct IRExpr expr_v = irExpr(var->expr, ctx);
      ctx->block = expr_v.block;

      if (var->symbol->needAlloca) {
        struct IRInstruction *e_inst = getInst(ctx->func, expr_v.operand.ref);
        if (e_inst != NULL && e_inst->opcode == OPCODE_ALLOCA && var->symbol->type->kind != Type_Pointer) {
          var->symbol->index = expr_v.operand.ref;
          continue;
        }

        if (ctx->block->instructions[ctx->block->instructions_len - 1].opcode == OPCODE_LOAD) {
          (*ctx->block->reg)--;
          expr_v.operand.ref = ctx->block->instructions[ctx->block->instructions_len - 1].operands[0].ref;
          ctx->block->instructions_len--;
        }

        struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
        inst->elem_type = resolveTypeIR(ctx->module, var->symbol->type, ctx->arena);
        struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
        store->operands[store->operands_len++] = expr_v.operand;
        addOperandRef(2, inst->vl, inst->elem_type, store);
        var->symbol->index = inst->vl;
        continue;
      }
      
      if (expr_v.operand.kind == Operand_Constant) {
        struct IRInstruction *inst = newInst(OPCODE_CONST, var->symbol->type, 1, 1, ctx->block, ctx);
        inst->operands[inst->operands_len++] = expr_v.operand;
        expr_v.operand.ref = inst->vl;
      }

      if (var->expr->kind == Expr_Literal && var->expr->expr_literal.kind == LITERAL_STRING) {
        struct IRInstruction *inst = newInst(OPCODE_CONST, NULL, 1, 1, ctx->block, ctx);
        inst->type = ctx->module->globals[ctx->module->globals_len - 1].type;
        inst->operands[inst->operands_len++] = expr_v.operand;
        setCurrentDef(ctx->func->ssa, &var->name, 0, inst->vl, inst->type, ctx->block, ctx->arena);
      } else {
        setCurrentDef(ctx->func->ssa, &var->name, 0, expr_v.operand.ref, expr_v.operand.op_type, ctx->block, ctx->arena);
      }

      continue;
    }

    struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
    inst->elem_type = resolveTypeIR(ctx->module, var->symbol->type, ctx->arena);
    if (var->symbol->needAlloca)
      var->symbol->index = inst->vl;
    else setCurrentDef(ctx->func->ssa, &var->name, 0, inst->vl, inst->type, ctx->block, ctx->arena);
  }
}

void irDecl(struct Decl *decl, struct MIRContext *ctx) {
  if (decl->kind == Decl_Variable) irVarLocal(decl, ctx);
}
