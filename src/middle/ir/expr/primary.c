#include "expr.h"
#include <stdio.h>
#include <utils/numeric.h>
#include <string.h>

void fillArray(int64_t vl, struct Expr *expr, struct MIRContext *ctx);

void fillStruct(int64_t vl, struct IRType *type, struct Expr *expr, struct MIRContext *ctx) {
  for (int i = 0; i < expr->expr_struct.fields_len; i++) {
    struct IRInstruction *field = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
    field->elem_type = *type;
    addOperandRef(2, vl, field->elem_type, field);

    field->operands[field->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    field->operands[field->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = expr->expr_struct.fields[i].index
      }
    };

    if (expr->expr_struct.fields[i].expr->kind != Expr_Struct) {
      if (expr->expr_struct.fields[i].expr->kind == Expr_Array)
        fillArray(field->vl, expr->expr_struct.fields[i].expr, ctx);
      else {
        struct IRExpr expr_o = irExpr(expr->expr_struct.fields[i].expr, ctx);
        ctx->block = expr_o.block;
        struct Type *ftype = expr->expr_struct.fields[i].expr->type;

        if (ftype->kind == Type_Slice || ftype->kind == Type_Named) {
          struct IRType ftype_ir = resolveTypeIR(ctx->module, ftype, ctx->arena); 
          emitCopyAggregate(&expr_o.operand, field->vl, &ftype_ir, ctx);
        } else {
          struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
          store->operands[store->operands_len++] = expr_o.operand;
          addOperandRef(2, field->vl, field->type, store);
        }
      }
    } else {
      struct IRType elem_type = ctx->module->globals[expr->expr_struct.fields[i].expr->expr_struct.symbol->index].type;
      fillStruct(field->vl, &elem_type, expr->expr_struct.fields[i].expr, ctx);
    }
  }
}

struct IRExpr irStructExpr(struct Expr *expr, struct MIRContext *ctx) {
  struct IRType type = expr->expr_struct.symbol->symbol_struct.type;
  struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
  inst->elem_type = type; 
  fillStruct(inst->vl, &type, expr, ctx);

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}

void fillArray(int64_t vl, struct Expr *expr, struct MIRContext *ctx) {
  for (int i = 0; i < expr->expr_array.exprs_len; i++) {
    struct IRInstruction *gep = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
    gep->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
    addOperandRef(2, vl, gep->elem_type, gep);

    gep->operands[gep->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    gep->operands[gep->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = i
      }
    };

    if (expr->expr_array.exprs[i]->kind != Expr_Array) {
      if (expr->expr_array.exprs[i]->kind == Expr_Struct) {
        struct IRType type = ctx->module->globals[expr->expr_array.exprs[i]->expr_struct.symbol->index].type;
        fillStruct(gep->vl, &type, expr->expr_array.exprs[i], ctx);
      } else {
        struct IRExpr expr_o = irExpr(expr->expr_array.exprs[i], ctx);
        ctx->block = expr_o.block;
        struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
        store->operands[store->operands_len++] = expr_o.operand;
        addOperandRef(2, gep->vl, gep->type, store);
      } 
    } else fillArray(gep->vl, expr->expr_array.exprs[i], ctx);
  }
}

struct IRExpr irArray(struct Expr *expr, struct MIRContext *ctx) {
  struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx); 
  inst->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
  fillArray(inst->vl, expr, ctx);
  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = inst->vl
    }
  };
}

struct IRExpr irId(struct Expr *expr, struct MIRContext *ctx) {
  struct Symbol *symbol = expr->kind == Expr_Namespace ? expr->expr_namespace.symbol : expr->expr_identifier.symbol;
  int64_t vl;

  if (symbol->kind == Symbol_Function) {
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_String,
        .string = &symbol->name
      }
    };
  }

  if (symbol->isGlobal) {
    struct IRGlobal *global = &ctx->module->globals[symbol->index];
    if (global->type.kind != IRTYPEK_STRUCT && global->type.kind != IRTYPEK_ARRAY) {
      struct IRInstruction *inst = newInst(OPCODE_LOAD, symbol->type, 1, 1, ctx->block, ctx);
      addOperandGlobal(&symbol->name, inst->type, inst);
      vl = inst->vl;
    } else {
      return (struct IRExpr){
        .operand = (struct IROperand){
          .kind = Operand_Global,
          .string = global->name
        }
      };
    }
  } else {
    if (symbol->needAlloca) {
      struct IRInstruction *d_inst = getInst(ctx->func, symbol->index);
      if (d_inst != NULL && d_inst->opcode == OPCODE_ALLOCA && d_inst->elem_type.kind != IRTYPEK_STRUCT && d_inst->elem_type.kind != IRTYPEK_ARRAY) {
        struct IRInstruction *inst = newInst(OPCODE_LOAD, NULL, 1, 1, ctx->block, ctx);
        addOperandRef(2, d_inst->vl, d_inst->elem_type, inst);
        inst->type = d_inst->elem_type;
        vl = inst->vl;
      } else vl = symbol->index;
    } else {
      struct IRDef *def = readVariable(ctx->func->ssa, &symbol->name, resolveTypeIR(ctx->module, symbol->type, ctx->arena), ctx->block, ctx->arena);
      if (def->isParam) {
        vl = def->vl;
      } else {
        struct IRInstruction *d_inst = getInst(ctx->func, def->vl);
        if (d_inst != NULL && d_inst->opcode == OPCODE_ALLOCA && d_inst->elem_type.kind != IRTYPEK_STRUCT && d_inst->elem_type.kind != IRTYPEK_ARRAY) {
          struct IRInstruction *inst = newInst(OPCODE_LOAD, NULL, 1, 1, ctx->block, ctx);
          addOperandRef(2, d_inst->vl, d_inst->elem_type, inst);
          inst->type = d_inst->elem_type;
          vl = inst->vl;
        } else vl = def->vl;
      }
    } 
  };

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = vl
    }
  };
}

struct IRExpr irThis(struct Expr *expr, struct MIRContext *ctx) {
  if (expr->expr_this.str.start == NULL) {
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Register,
        .ref = ctx->func->params[0].vl
      }
    };
  }

  struct IRInstruction *inst = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
  inst->elem_type = expr->expr_this.symbol->symbol_struct.type;
  addOperandRef(2, 0, inst->elem_type, inst);

  inst->operands[inst->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = 0
    }
  };

  struct Symbol *symbol = hashmap_get(expr->expr_this.symbol->symbol_struct.public, &expr->expr_this.str);
  if (symbol == NULL) symbol = hashmap_get(expr->expr_this.symbol->symbol_struct.private, &expr->expr_this.str);

  inst->operands[inst->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = symbol->index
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

  struct IRInstruction *load = newInst(OPCODE_LOAD, symbol->type, 1, 1, ctx->block, ctx);
  addOperandRef(2, inst->vl, inst->elem_type, load);

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .ref = load->vl
    }
  };
}

struct IRExpr irLiteral(struct Expr *expr, struct MIRContext *ctx) {
  if (expr->expr_literal.kind == LITERAL_STRING) {
    if (ctx->module->globals_len == ctx->module->globals_cap) {
      size_t oldCap = ctx->module->globals_cap;
      ctx->module->globals_cap *= 2;
      struct IRGlobal *temp = arena_alloc(ctx->arena, ctx->module->globals_cap * sizeof(struct IRGlobal));
      memcpy(temp, ctx->module->globals, oldCap * sizeof(struct IRGlobal));
      ctx->module->globals = temp;
    }

    struct IRType *typebase = arena_alloc(ctx->arena, sizeof(struct IRType));
    typebase->kind = IRTYPEK_OTHER;
    typebase->other = IRTYPE_i8;
    struct IRType type;
    type.kind = IRTYPEK_ARRAY;
    type.array.type = typebase;
    type.array.size = expr->expr_literal.literal.string.length + 1;

    struct String *name = arena_alloc(ctx->arena, sizeof(struct String));
    *name = (struct String){
      .length = strlen(ctx->module->name) + getNumCase(ctx->module->globals_len) + 6
    };
    char *str = arena_alloc(ctx->arena, name->length);
    snprintf(str, name->length, "_W_%s_g%ld", ctx->module->name, ctx->module->globals_len);
    name->start = str;

    struct IRGlobal global = (struct IRGlobal){
      .name = name,
      .type = type,
      .value = (struct IROperand){
        .kind = Operand_Constant,
        .constant = (struct IRValue){
          .kind = Value_String,
          .s = &expr->expr_literal.literal.string
        }
      }
    };

    ctx->module->globals[ctx->module->globals_len++] = global;
    return (struct IRExpr){
      .operand = (struct IROperand){
        .kind = Operand_Global,
        .string = global.name
      }
    };
  }

  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Constant,
      .constant = irNumber(expr)
    }
  };
}

void generate_template_call(struct Hashmap *hmap, int64_t reg, const char *name, struct IROperand *args, struct MIRContext *ctx) {
  struct String target = { .start = name, .length = strlen(name) };
  struct Symbol *symbol = hashmap_get(hmap, &target);
  struct IROperand operand = (struct IROperand){
    .kind = Operand_Call,
    .op_type = { .kind = IRTYPEK_OTHER, .other = IRTYPE_void },
    .call = (struct IRCall){
      .operand = arena_alloc(ctx->arena, sizeof(struct IROperand)),
      .args = arena_alloc(ctx->arena, (symbol->symbol_function.params_len + 1) * sizeof(struct IROperand)),
      .args_len = symbol->symbol_function.params_len + 1,
      .is_extern = 0
    }
  };
  *operand.call.operand = (struct IROperand){
    .kind = Operand_String,
    .op_type = resolveTypeIR(ctx->module, symbol->type, ctx->arena),
    .string = &symbol->name
  };
  operand.call.args[0] = (struct IROperand){
    .kind = Operand_Register,
    .op_type = IRTYPE_PTR,
    .ref = reg
  };
  for (int i = 1; i <= symbol->symbol_function.params_len; i++)
    operand.call.args[i] = args[i - 1];
  struct IRInstruction *inst = newInst(OPCODE_CALL, NULL, 0, 1, ctx->block, ctx);
  inst->type = operand.op_type;
  inst->operands[inst->operands_len++] = operand;
}

struct IRExpr irTemplate(struct Expr *expr, struct MIRContext *ctx) {
  struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
  inst->elem_type = resolveTypeIR(ctx->module, expr->expr_template.symbol->type, ctx->arena);
  struct String target = { .start = "new", .length = 3 };
  struct Symbol *symbol = hashmap_get(expr->expr_template.symbol->symbol_struct.public, &target);
  struct IROperand operand = (struct IROperand){
    .kind = Operand_Call,
    .op_type = resolveTypeIR(ctx->module, expr->expr_template.symbol->type, ctx->arena),
    .call = (struct IRCall){
      .operand = arena_alloc(ctx->arena, sizeof(struct IROperand)),
      .args = arena_alloc(ctx->arena, sizeof(struct IROperand)),
      .args_len = 1,
      .is_extern = 0
    }
  };
  *operand.call.operand = (struct IROperand){
    .kind = Operand_String,
    .op_type = resolveTypeIR(ctx->module, symbol->type, ctx->arena),
    .string = &symbol->name
  };
  operand.call.args[0] = (struct IROperand){
    .kind = Operand_Register,
    .op_type = IRTYPE_PTR,
    .ref = inst->vl
  };
  struct IRInstruction *call = newInst(OPCODE_CALL, expr->expr_template.symbol->type, 1, 1, ctx->block, ctx);
  call->operands[call->operands_len++] = operand;
  for (int i = 0; i < expr->expr_template.parts_len; i++) {
    struct Expr *part = expr->expr_template.parts[i];
    struct IRExpr part_e = irExpr(part, ctx);
    ctx->block = part_e.block;
    if (cmpTP(part->type, Primitive_Char)) {
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = part_e.operand;
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_char", args, ctx);
    }

    else if (cmpTP(part->type, Primitive_Boolean)) {
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = part_e.operand;
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_bool", args, ctx);
    }

    else if (isSignedInteger(part->type) || part->type->kind == Type_Enum) {
      struct IROperand op = part_e.operand;
      if (!cmpTP(part->type, Primitive_Long)) {
        struct Type *type = arena_alloc(ctx->arena, sizeof(struct Type));
        type->kind = Type_Primitive;
        type->line = part->type->line;
        type->column = part->type->column;
        type->type_primitive.type = Primitive_Long;
        type->type_primitive.is_constant = 0;

        struct IRInstruction *ext = newInst(OPCODE_SEXT, type, 1, 2, ctx->block, ctx);
        ext->operands[ext->operands_len++] = part_e.operand;
        addOperandType(type, ext, ctx);
        op = (struct IROperand){
          .kind = Operand_Register,
          .op_type = { .kind = IRTYPEK_OTHER, .other = IRTYPE_i64 },
          .ref = ext->vl
        };
      }
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = op;
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_int", args, ctx);
    }

    else if (isUnsignedInteger(part->type)) {
      struct IROperand op = part_e.operand;
      if (!cmpTP(part->type, Primitive_Ulong)) {
        struct Type *type = arena_alloc(ctx->arena, sizeof(struct Type));
        type->kind = Type_Primitive;
        type->line = part->type->line;
        type->column = part->type->column;
        type->type_primitive.type = Primitive_Ulong;
        type->type_primitive.is_constant = 0;

        struct IRInstruction *ext = newInst(OPCODE_ZEXT, type, 1, 2, ctx->block, ctx);
        ext->operands[ext->operands_len++] = part_e.operand;
        addOperandType(type, ext, ctx);
        op = (struct IROperand){
          .kind = Operand_Register,
          .op_type = { .kind = IRTYPEK_OTHER, .other = IRTYPE_i64 },
          .ref = ext->vl
        };
      }
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = op;
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_uint", args, ctx);
    }

    else if (isFloating(part->type)) {
      struct IROperand op = part_e.operand;
      if (cmpTP(part->type, Primitive_Float)) {
        struct Type *type = arena_alloc(ctx->arena, sizeof(struct Type));
        type->kind = Type_Primitive;
        type->line = part->type->line;
        type->column = part->type->column;
        type->type_primitive.type = Primitive_Double;
        type->type_primitive.is_constant = 0;

        struct IRInstruction *ext = newInst(OPCODE_FPEXT, type, 1, 2, ctx->block, ctx);
        ext->operands[ext->operands_len++] = part_e.operand;
        addOperandType(type, ext, ctx);
        op = (struct IROperand){
          .kind = Operand_Register,
          .op_type = { .kind = IRTYPEK_OTHER, .other = IRTYPE_f64 },
          .ref = ext->vl
        };
      }

      struct IROperand *args = arena_alloc(ctx->arena, 2 * sizeof(struct IROperand));
      args[0] = op;
      args[1] = (struct IROperand){
        .kind = Operand_Constant,
        .op_type = (struct IRType){ .kind = IRTYPEK_OTHER, .other = IRTYPE_i32 },
        .constant = (struct IRValue){
          .kind = Value_Int,
          .i = expr->expr_template.precision
        }
      };
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_float", args, ctx);
    }

    else if (part->type->kind == Type_Array && part->type->type_array.is_string) {
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = part_e.operand;
      buildSlice(args, part->type, ctx);
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_schar", args, ctx);
    }

    else if (part->type->kind == Type_Slice && cmpTP(part->type->type_slice, Primitive_Char)) {
      struct IROperand *args = arena_alloc(ctx->arena, sizeof(struct IROperand));
      *args = part_e.operand;
      generate_template_call(expr->expr_template.symbol->symbol_struct.public, inst->vl, "append_schar", args, ctx);
    }
  }
  struct IRInstruction *slice = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
  slice->elem_type = resolveTypeIR(ctx->module, expr->type, ctx->arena);
  target = (struct String){ .start = "as_slice", .length = 8 };
  symbol = hashmap_get(expr->expr_template.symbol->symbol_struct.public, &target);
  operand = (struct IROperand){
    .kind = Operand_Call,
    .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
    .call = (struct IRCall){
      .operand = arena_alloc(ctx->arena, sizeof(struct IROperand)),
      .args = arena_alloc(ctx->arena, 2 * sizeof(struct IROperand)),
      .args_len = 2,
      .is_extern = 0
    }
  };
  *operand.call.operand = (struct IROperand){
    .kind = Operand_String,
    .op_type = resolveTypeIR(ctx->module, symbol->type, ctx->arena),
    .string = &symbol->name
  };
  operand.call.args[0] = (struct IROperand){
    .kind = Operand_Register,
    .op_type = IRTYPE_PTR,
    .ref = inst->vl
  };
  operand.call.args[1] = (struct IROperand){
    .kind = Operand_Register,
    .op_type = IRTYPE_PTR,
    .ref = slice->vl
  };
  struct IRInstruction *scall = newInst(OPCODE_CALL, expr->type, 1, 1, ctx->block, ctx);
  scall->operands[scall->operands_len++] = operand;
  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Register,
      .op_type = IRTYPE_PTR,
      .ref = slice->vl
    }
  };
}

struct IRExpr irSizeof(struct Expr *expr, struct MIRContext *ctx) {
  struct IRType type = resolveTypeIR(ctx->module, expr->expr_sizeof, ctx->arena);
  return (struct IRExpr){
    .operand = (struct IROperand){
      .kind = Operand_Constant,
      .op_type = resolveTypeIR(ctx->module, expr->type, ctx->arena),
      .constant = (struct IRValue){
        .kind = Value_UInt,
        .u = sizeOf(&type)
      }
    }
  };
}
