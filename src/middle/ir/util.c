#include "ir.h"
#include <utils/error.h>
#include <utils/numeric.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

struct IRType resolveTypeIR(struct IRModule *module, struct Type *type, struct Arena *arena) {
  struct IRType t = {0};

  if (type == NULL || type->kind == Type_Auto)
    t.kind = IRTYPEK_NULL;

  else if (type->kind == Type_Primitive) {
    t.kind = IRTYPEK_OTHER;

    if (cmpTP(type, Primitive_Void))
      t.other = IRTYPE_void;
    else if (cmpTP(type, Primitive_Boolean))
      t.other = IRTYPE_i1;
    else if (cmpTP(type, Primitive_Char))
      t.other = IRTYPE_i8;
    else if (cmpTP(type, Primitive_Byte) || cmpTP(type, Primitive_Ubyte))
      t.other = IRTYPE_i8;
    else if (cmpTP(type, Primitive_Short) || cmpTP(type, Primitive_Ushort))
      t.other = IRTYPE_i16;
    else if (cmpTP(type, Primitive_Integer) || cmpTP(type, Primitive_Uinteger))
      t.other = IRTYPE_i32;
    else if (cmpTP(type, Primitive_Long) || cmpTP(type, Primitive_Ulong))
      t.other = IRTYPE_i64;
    else if (cmpTP(type, Primitive_Float))
      t.other = IRTYPE_f32;
    else if (cmpTP(type, Primitive_Double))
      t.other = IRTYPE_f64;
  }

  else if (type->kind == Type_Pointer || type->kind == Type_Function) {
    t.kind = IRTYPEK_OTHER;
    t.other = IRTYPE_ptr;
  }

  else if (type->kind == Type_Array) {
    t.kind = IRTYPEK_ARRAY;
    t.array.type = arena_alloc(arena, sizeof(struct IRType));
    *t.array.type = resolveTypeIR(module, type->type_array.base, arena);
    t.array.size = type->type_array.expr_resolved;
  }

  else if (type->kind == Type_Named)
    t = type->type_named.symbol->symbol_struct.type; 

  else if (type->kind == Type_Enum)
    t = resolveTypeIR(module, type->type_enum.type, arena);

  else if (type->kind == Type_Typeof)
    t = resolveTypeIR(module, type->type_typeof.type, arena);

  else if (type->kind == Type_Slice) {
    t.kind = IRTYPEK_STRUCT;
    t.struct_.types = arena_alloc(arena, 2 * sizeof(struct IRType));
    t.struct_.types[0] = (struct IRType){ .kind = IRTYPEK_OTHER, .other = IRTYPE_ptr };
    t.struct_.types[1] = (struct IRType){ .kind = IRTYPEK_OTHER, .other = IRTYPE_i64 };
    t.struct_.types_len = 2;
    t.struct_.offsets = arena_alloc(arena, 2 * sizeof(size_t));
    t.struct_.offsets[0] = 0;
    t.struct_.offsets[1] = 8;
    t.struct_.alignment = 8;
    t.struct_.size = 16;
  }

  return t;
}

struct IRDef *setCurrentDef(struct Hashmap *hmap, struct String *str, uint8_t isParam, int64_t vl, struct IRType type, struct IRBasicBlock *block, struct Arena *arena) {
  struct String name = getName(str, block->index, arena);
  struct IRDef *def = arena_alloc(arena, sizeof(struct IRDef));
  *def = (struct IRDef){
    .isParam = isParam,
    .block = block,
    .vl = vl,
    .type = type
  };

  hashmap_set(hmap, &name, def, arena);
  return def;
}

struct IRDef *getCurrentDef(struct Hashmap *hmap, struct String *str, struct IRBasicBlock *block, struct Arena *arena) {
  struct String name = getName(str, block->index, arena);
  struct IRDef *def = hashmap_get(hmap, &name);
  return def;
}

struct Phi {
  struct IRInstruction *inst;
  int64_t index;
};

struct Phi addPhi(size_t operands_len, struct IRBasicBlock *block, struct Arena *arena) {
  if (block->instructions_len == block->instructions_cap) {
    size_t oldCap = block->instructions_cap;
    block->instructions_cap *= 2;
    struct IRInstruction *temp = arena_alloc(arena, block->instructions_cap * sizeof(struct IRInstruction));
    memcpy(temp, block->instructions, oldCap * sizeof(struct IRInstruction));
    block->instructions = temp;
  }

  int index = 0;

  while (index < block->instructions_len && block->instructions[index].opcode == OPCODE_PHI)
    index++;

  if (index < block->instructions_len)
    memmove(&block->instructions[index + 1], &block->instructions[index], (block->instructions_len - index) * sizeof(struct IRInstruction));

  block->instructions[index] = (struct IRInstruction){
    .opcode = OPCODE_PHI,
    .vl = (*block->reg)++,
    .operands = arena_alloc(arena, operands_len * sizeof(struct IROperand)),
    .operands_len = 0
  };

  block->instructions_len++;
  return (struct Phi){
    .inst = &block->instructions[index],
    .index = index
  };
}

struct IRDef *readVariable(struct Hashmap *hmap, struct String *str, struct IRType type, struct IRBasicBlock *block, struct Arena *arena) {
  struct IRDef *def = getCurrentDef(hmap, str, block, arena);
  if (def != NULL) return def;

  if (!block->sealed) {
    struct Phi phi = addPhi(1, block, arena);
    struct IRInstruction *inst = phi.inst;
    inst->type = type;
    struct IRDef *new_def = setCurrentDef(hmap, str, 0, inst->vl, inst->type, block, arena);
    if (block->imcomplete_phis_len == block->imcomplete_phis_cap) {
      size_t oldCap = block->imcomplete_phis_cap;
      block->imcomplete_phis_cap *= 2;
      struct IRImcompletePhi *temp = arena_alloc(arena, block->imcomplete_phis_cap * sizeof(struct IRImcompletePhi));
      memcpy(temp, block->imcomplete_phis, oldCap * sizeof(struct IRImcompletePhi));
      block->imcomplete_phis = temp;
    }
    block->imcomplete_phis[block->imcomplete_phis_len++] = (struct IRImcompletePhi){
      .name = str,
      .type = type,
      .index = phi.index
    };
    return new_def;
  }

  struct IRInstruction *inst = addPhi(block->prevs_len, block, arena).inst;
  inst->type = type;
  struct IRDef *new_def = setCurrentDef(hmap, str, 0, inst->vl, inst->type, block, arena);

  if (block->prevs_len == 1) {
    struct IRDef *def = readVariable(hmap, str, type, block->prevs[0], arena);
    if (def->isParam)
      addOperandPhi(def->vl, def->type, block->prevs[0], inst);
    else addOperandPhi(def->vl, def->type, block->prevs[0], inst);
    return new_def;
  }

  for (int i = 0; i < block->prevs_len; i++) {
    struct IRDef *def = readVariable(hmap, str, type, block->prevs[i], arena);
    if (def->isParam)
      addOperandPhi(def->vl, def->type, block->prevs[i], inst);
    else addOperandPhi(def->vl, def->type, block->prevs[i], inst);
  }

  return new_def;
}

void sealBlock(struct Hashmap *hmap, struct IRBasicBlock *block, struct Arena *arena) {
  block->sealed = 1;

  for (int i = 0; i < block->imcomplete_phis_len; i++) {
    struct IRInstruction *phi = &block->instructions[block->imcomplete_phis[i].index];
    phi->operands = arena_alloc(arena, block->prevs_len * sizeof(struct IROperand));
    for (int j = 0; j < block->prevs_len; j++) {
      struct IRDef *def = readVariable(hmap, block->imcomplete_phis[i].name, block->imcomplete_phis[i].type, block->prevs[j], arena);
      if (def->isParam)
        addOperandPhi(def->vl, def->type, block->prevs[j], phi);
      else addOperandPhi(def->vl, def->type, block->prevs[j], phi);
    }
  }
  block->imcomplete_phis_len = 0;
}

struct String getName(struct String *str, int block_index, struct Arena *arena) {
  size_t len = str->length + getNumCase(block_index) + 2;
  char *buff = arena_alloc(arena, len);
  snprintf(buff, len, "%.*s:%d", str->length, str->start, block_index);

  return (struct String){
    .length = len,
    .start = buff
  };
}

struct IRValue irNumber(struct Expr *expr) {
  struct IRValue value;

  if (expr->expr_literal.kind == LITERAL_INTEGER || expr->expr_literal.kind == LITERAL_BOOLEAN) {
    value.kind = Value_Int;
    value.i = expr->expr_literal.literal.numInt;
  }

  if (expr->expr_literal.kind == LITERAL_LONG) {
    value.kind = Value_Long;
    value.i = expr->expr_literal.literal.numInt;
  }

  else if (expr->expr_literal.kind == LITERAL_UINTEGER) {
    value.kind = Value_UInt;
    value.u = expr->expr_literal.literal.numUint;
  }

  else if (expr->expr_literal.kind == LITERAL_ULONG) {
    value.kind = Value_ULong;
    value.u = expr->expr_literal.literal.numUint;
  }

  else if (expr->expr_literal.kind == LITERAL_CHAR) {
    value.kind = Value_Char;
    value.u = expr->expr_literal.literal.numUint;
  }

  else if (expr->expr_literal.kind == LITERAL_FLOAT) {
    value.kind = Value_Float;
    value.f = expr->expr_literal.literal.numFloat;
  }
  
  else if (expr->expr_literal.kind == LITERAL_DOUBLE) {
    value.kind = Value_Double;
    value.d = expr->expr_literal.literal.numDouble;
  }

  return value;
}

struct IRValue irValueGlobal(struct Expr *expr, struct Arena *arena) {
  if (expr == NULL) {
    return (struct IRValue){
      .kind = Value_Int,
      .i = 0
    };
  }

  if (expr->kind == Expr_Literal) {
    if (expr->expr_literal.kind == LITERAL_STRING) {
      if (expr->type->kind == Type_Array) {
        return (struct IRValue){
          .kind = Value_String,
          .s = &expr->expr_literal.literal.string
        };
      }
    }

    return irNumber(expr);
  }

  if (expr->kind == Expr_Array) {
    struct IRValue value = (struct IRValue){
      .kind = Value_Array,
      .a.elems = arena_alloc(arena, expr->expr_array.exprs_len * sizeof(struct IRValue)),
      .a.elems_len = expr->expr_array.exprs_len
    };

    for (int i = 0; i < expr->expr_array.exprs_len; i++)
      value.a.elems[i] = irValueGlobal(expr->expr_array.exprs[i], arena);

    return value;
  }

  struct IRValue value = {0};
  struct IRValue lvalue = irValueGlobal(expr->expr_binary.left, arena);
  struct IRValue rvalue = irValueGlobal(expr->expr_binary.right, arena);
  value.kind = lvalue.kind;

  if (expr->expr_binary.op == TOKEN_PLUS) {
    if (value.kind == Value_Int || value.kind == Value_Long)
      value.i = lvalue.i + rvalue.i;
    else if (value.kind == Value_UInt || value.kind == Value_ULong)
      value.u = lvalue.u + rvalue.u;
    else if (value.kind == Value_Float)
      value.f = lvalue.f + rvalue.f;
    else value.d = lvalue.d + rvalue.d;
  }

  if (expr->expr_binary.op == TOKEN_MINUS) {
    if (value.kind == Value_Int || value.kind == Value_Long)
      value.i = lvalue.i - rvalue.i;
    else if (value.kind == Value_UInt || value.kind == Value_ULong)
      value.u = lvalue.u - rvalue.u;
    else if (value.kind == Value_Float)
      value.f = lvalue.f - rvalue.f;
    else value.d = lvalue.d - rvalue.d;
  }

  if (expr->expr_binary.op == TOKEN_ASTERISK) {
    if (value.kind == Value_Int || value.kind == Value_Long)
      value.i = lvalue.i * rvalue.i;
    else if (value.kind == Value_UInt || value.kind == Value_ULong)
      value.u = lvalue.u * rvalue.u;
    else if (value.kind == Value_Float)
      value.f = lvalue.f * rvalue.f;
    else value.d = lvalue.d * rvalue.d;
  }

  if (expr->expr_binary.op == TOKEN_SLASH) {
    if (value.kind == Value_Int || value.kind == Value_Long)
      value.i = lvalue.i / rvalue.i;
    else if (value.kind == Value_UInt || value.kind == Value_ULong)
      value.u = lvalue.u / rvalue.u;
    else if (value.kind == Value_Float)
      value.f = lvalue.f / rvalue.f;
    else value.d = lvalue.d / rvalue.d;
  }

  if (expr->expr_binary.op == TOKEN_MOD) {
    if (value.kind == Value_Int || value.kind == Value_Long)
      value.i = lvalue.i % rvalue.i;
    else if (value.kind == Value_UInt || value.kind == Value_ULong)
      value.u = lvalue.u % rvalue.u;
    else if (value.kind == Value_Float)
      value.f = fmodf(lvalue.f, rvalue.f);
    else value.d = fmod(lvalue.d, rvalue.d);
  }

  return value;
}

size_t sizeOf(struct IRType *type) {
  if (type->kind == IRTYPEK_ARRAY)
    return type->array.size * sizeOf(type->array.type);

  if (type->kind == IRTYPEK_STRUCT)
    return type->struct_.size;

  if (type->kind == IRTYPEK_OTHER) {
    switch (type->other) {
      case IRTYPE_i1:
      case IRTYPE_i8:
        return 1;
      case IRTYPE_i16:
        return 2;
      case IRTYPE_f32:
      case IRTYPE_i32:
        return 4;
      case IRTYPE_f64:
      case IRTYPE_i64:
      case IRTYPE_ptr:
        return 8;
      default:
        return 0;
    }
  }

  return 0;
}

size_t alignOf(struct IRType *type) {
  if (type->kind == IRTYPEK_ARRAY)
    return alignOf(type->array.type);

  if (type->kind == IRTYPEK_STRUCT)
    return type->struct_.alignment;

  return sizeOf(type);
}

struct IRInstruction *getInst(struct IRFunction *func, int64_t vl) {
  for (int i = 0; i < func->blocks_len; i++) {
    for (int j = 0; j < func->blocks[i]->instructions_len; j++) {
      if (func->blocks[i]->instructions[j].vl != vl) continue;
      return &func->blocks[i]->instructions[j];
    }
  }
  return NULL;
}

void buildSlice(struct IROperand *operand, struct Type *type, struct MIRContext *ctx) {
  struct Type slice_type = { .kind = Type_Slice, .type_slice = type->type_array.base };
  struct IRInstruction *inst = newInst(OPCODE_ALLOCA, NULL, 1, 0, ctx->block, ctx);
  inst->elem_type = resolveTypeIR(ctx->module, &slice_type, ctx->arena);
  struct IRInstruction *gep = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
  gep->elem_type = inst->elem_type;
  addOperandRef(2, inst->vl, inst->elem_type, gep);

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
      .i = 0
    }
  };

  struct IROperand op = *operand;
  op.op_type = IRTYPE_PTR;
  struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
  store->operands[store->operands_len++] = op;
  addOperandRef(2, gep->vl, gep->type, store);

  struct IRInstruction *gep2 = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
  gep2->elem_type = inst->elem_type;
  addOperandRef(2, inst->vl, inst->elem_type, gep2);

  gep2->operands[gep2->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = 0
    }
  };

  gep2->operands[gep2->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i32,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = 1
    }
  };

  struct IRInstruction *store2 = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);

  store2->operands[store2->operands_len++] = (struct IROperand){
    .kind = Operand_Constant,
    .op_type.kind = IRTYPEK_OTHER,
    .op_type.other = IRTYPE_i64,
    .constant = (struct IRValue){
      .kind = Value_Int,
      .i = type->type_array.is_string ? type->type_array.expr_resolved - 1 : type->type_array.expr_resolved
    }
  };

  addOperandRef(2, gep2->vl, gep2->type, store2);

  *operand = (struct IROperand){
    .kind = Operand_Register,
    .op_type = IRTYPE_PTR,
    .ref = inst->vl
  };
}

void emitCopyAggregate(struct IROperand *operand, int64_t vl, struct IRType *type, struct MIRContext *ctx) {
  for (int i = 0; i < type->struct_.types_len; i++) {
    struct IRInstruction *gep = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
    gep->elem_type = *type;
    gep->operands[gep->operands_len++] = *operand;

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

    struct IRInstruction *gep2 = newInst(OPCODE_GEP, NULL, 1, 3, ctx->block, ctx);
    gep2->elem_type = *type;
    addOperandRef(2, vl, IRTYPE_PTR, gep2);

    gep2->operands[gep2->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = 0
      }
    };

    gep2->operands[gep2->operands_len++] = (struct IROperand){
      .kind = Operand_Constant,
      .op_type.kind = IRTYPEK_OTHER,
      .op_type.other = IRTYPE_i32,
      .constant = (struct IRValue){
        .kind = Value_Int,
        .i = i
      }
    };

    if (type->struct_.types[i].kind == IRTYPEK_STRUCT) {
      struct IROperand src = (struct IROperand){
        .kind = Operand_Register,
        .op_type = IRTYPE_PTR,
        .ref = gep->vl
      };
      emitCopyAggregate(&src, gep2->vl, &type->struct_.types[i], ctx);
      continue;
    }

    struct IRInstruction *load = newInst(OPCODE_LOAD, NULL, 1, 1, ctx->block, ctx);
    load->type = type->struct_.types[i];
    addOperandRef(2, gep->vl, gep->type, load);

    struct IRInstruction *store = newInst(OPCODE_STORE, NULL, 0, 2, ctx->block, ctx);
    addOperandRef(2, load->vl, load->type, store);
    addOperandRef(2, gep2->vl, gep2->type, store);
  }
}
