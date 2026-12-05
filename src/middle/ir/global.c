#include "ir.h"
#include <stdio.h>
#include <utils/numeric.h>
#include <string.h>

void irVar(struct Decl *decl, struct IRModule *module, struct Arena *arena, uint8_t is_public) {
  for (int i = 0; i < decl->decl_variable.vars_len; i++) {
    struct Var *var = &decl->decl_variable.vars[i];
    if (module->globals_len == module->globals_cap) {
      size_t oldCap = module->globals_cap;
      module->globals_cap *= 2;
      struct IRGlobal *temp = arena_alloc(arena, module->globals_cap * sizeof(struct IRGlobal));
      memcpy(temp, module->globals, oldCap * sizeof(struct IRGlobal));
      module->globals = temp;
    }

    struct String *str = arena_alloc(arena, sizeof(struct String));
    *str = var->name;

    if (!decl->attr.no_mangle) {
      int len = strlen(module->name) + var->name.length + 5;
      char *buffer = arena_alloc(arena, len);
      snprintf(buffer, len, "_W_%s_%.*s", module->name, var->name.length, var->name.start);
      *str = (struct String){ .start = buffer, .length = len - 1 };
      var->symbol->name = *str;
    }

    int index = module->globals_len++;
    struct IRGlobal global = (struct IRGlobal){
      .name = str,
      .public = is_public,
      .type = resolveTypeIR(module, var->symbol->type, arena),
      .is_extern = decl->decl_variable.is_extern,
      .value = (struct IROperand){
        .kind = Operand_Constant,
        .op_type = resolveTypeIR(module, var->symbol->type, arena),
        .constant = 0
      }
    };

    if (var->expr != NULL) {
      if (var->expr->kind == Expr_Literal && var->expr->expr_literal.kind == LITERAL_STRING && var->symbol->type->kind != Type_Array) {
        if (module->globals_len == module->globals_cap) {
          size_t oldCap = module->globals_cap;
          module->globals_cap *= 2;
          struct IRGlobal *temp = arena_alloc(arena, module->globals_cap * sizeof(struct IRGlobal));
          memcpy(temp, module->globals, oldCap * sizeof(struct IRGlobal));
          module->globals = temp;
        }

        struct IRType *typebase = arena_alloc(arena, sizeof(struct IRType));
        typebase->kind = IRTYPEK_OTHER;
        typebase->other = IRTYPE_i8;
        struct IRType type;
        type.kind = IRTYPEK_ARRAY;
        type.array.type = typebase;
        type.array.size = var->expr->expr_literal.literal.string.length + 1;

        struct String *name = arena_alloc(arena, sizeof(struct String));
        *name = (struct String){
          .length = strlen(module->name) + getNumCase(module->globals_len) + 6
        };
        char *str = arena_alloc(arena, name->length);
        snprintf(str, name->length, "_W_%s_g%ld", module->name, module->globals_len);
        name->start = str;

        struct IRGlobal global2 = (struct IRGlobal){
          .name = name,
          .type = type,
          .value = (struct IROperand){
            .kind = Operand_Constant,
            .constant = (struct IRValue){
              .kind = Value_String,
              .s = &var->expr->expr_literal.literal.string
            }
          }
        };

        module->globals[module->globals_len++] = global2;
        global.value = (struct IROperand){
          .kind = Operand_Global,
          .string = global2.name
        };
        global.type = IRTYPE_PTR;
      } else global.value.constant = irValueGlobal(var->expr, arena);
    }

    var->symbol->isGlobal = 1;
    var->symbol->index = index;
    module->globals[index] = global;
  }
}

void irFunc(struct Decl *decl, struct IRModule *module, struct Arena *arena, uint8_t is_public) {
  if (decl->decl_function.is_extern) return;
  struct String *str = arena_alloc(arena, sizeof(struct String));
  *str = decl->decl_function.name;

  if (!decl->attr.no_mangle && (decl->decl_function.name.length != 4 || memcmp(decl->decl_function.name.start, "main", 4) != 0)) {
    int len = strlen(module->name) + decl->decl_function.name.length + 5;
    char *buffer = arena_alloc(arena, len);
    snprintf(buffer, len, "_W_%s_%.*s", module->name, decl->decl_function.name.length, decl->decl_function.name.start);
    *str = (struct String){ .start = buffer, .length = len - 1 };
    decl->decl_function.symbol->name = *str;
  }

  struct IRFunction *func = newFunc(str, 0, &decl->decl_function.params, module, arena);
  func->public = is_public;
  func->sret_vl = -1;

  if (decl->decl_function.retType->kind == Type_Named || decl->decl_function.retType->kind == Type_Slice) {
    func->params_len = decl->decl_function.params_len + 1; 
    func->sret_vl = 1;
  } else
    func->params_len = decl->decl_function.params_len; 

  func->params = arena_alloc(arena, func->params_len * sizeof(struct IRParameter));

  if (func->sret_vl != -1) {
    func->params[0].type = IRTYPE_PTR;
    func->params[0].vl = func->reg++;
    func->sret_vl = func->params[0].vl;
  }

  int offset = (func->sret_vl != -1 ? 1 : 0);
  for (int j = offset; j < func->params_len; j++) {
    func->params[j].type = resolveTypeIR(module, decl->decl_function.params[j - offset].type, arena);
    func->params[j].vl = func->reg++;
    setCurrentDef(func->ssa, &decl->decl_function.params[j - offset].name, 1, func->params[j].vl, func->params[j].type, func->blocks[0], arena);
  }

  struct MIRContext ctx = {
    module,
    func,
    func->blocks[0],
    arena
  };

  struct IRBasicBlock *block = irStmt(decl->decl_function.body, &ctx);

  if (!block->term) {
    struct IRInstruction *inst = newInst(OPCODE_RET, NULL, 0, 0, block, &ctx);
    block->term = 1;
  }
}

void irStruct(struct Decl *decl, struct IRModule *module, struct Arena *arena, uint8_t is_public) {
  if (module->globals_len == module->globals_cap) {
    size_t oldCap = module->globals_cap;
    module->globals_cap *= 2;
    struct IRGlobal *temp = arena_alloc(arena, module->globals_cap * sizeof(struct IRGlobal));
    memcpy(temp, module->globals, oldCap * sizeof(struct IRGlobal));
    module->globals = temp;
  }

  struct IRType type = {0};
  type.kind = IRTYPEK_STRUCT;
  type.struct_.types = arena_alloc(arena, decl->decl_struct.fields_len * sizeof(struct IRType));
  type.struct_.types_len = decl->decl_struct.fields_len;
  type.struct_.offsets = arena_alloc(arena, decl->decl_struct.fields_len * sizeof(size_t));
  type.struct_.alignment = 1;

  for (int i = 0; i < type.struct_.types_len; i++)
    type.struct_.types[i] = resolveTypeIR(module, decl->decl_struct.fields[i].type, arena);

  for (int i = 0; i < type.struct_.types_len; i++) {
    size_t size = sizeOf(&type.struct_.types[i]);
    size_t align = alignOf(&type.struct_.types[i]);

    if (align > type.struct_.alignment)
      type.struct_.alignment = align;

    if (type.struct_.size % align != 0)
      type.struct_.size += align - (type.struct_.size % align);

    type.struct_.offsets[i] = type.struct_.size;
    type.struct_.size += size;
  }

  if (type.struct_.size % type.struct_.alignment != 0)
    type.struct_.size += type.struct_.alignment - (type.struct_.size % type.struct_.alignment);

  decl->decl_struct.symbol->symbol_struct.type = type;
  int index = module->globals_len++;
  struct IRGlobal global = (struct IRGlobal){
    .name = &decl->decl_struct.name,
    .public = is_public,
    .type = type,
    .value = (struct IROperand){
      .kind = Operand_Type,
      .type = type
    }
  };
  
  decl->decl_struct.symbol->isGlobal = 1;
  decl->decl_struct.symbol->index = index;
  module->globals[index] = global;

  for (int i = 0; i < decl->decl_struct.methods_len; i++) {
    struct Method *method = &decl->decl_struct.methods[i];
    struct String *name = arena_alloc(arena, sizeof(struct String));
    int len = strlen(module->name) + decl->decl_struct.name.length + method->name.length + 6;
    char *buffer = arena_alloc(arena, len);
    snprintf(buffer, len, "_W_%s_%.*s_%.*s", module->name, decl->decl_struct.name.length, decl->decl_struct.name.start, method->name.length, method->name.start);
    *name = (struct String){ .start = buffer, .length = len - 1 };
    struct IRFunction *func = newFunc(name, 0, &method->params, module, arena);
    func->sret_vl = -1;
    struct Symbol *symbol = NULL;

    if (!method->private) {
      func->public = is_public;
      symbol = hashmap_get(decl->decl_struct.symbol->symbol_struct.public, &method->name);
    } else symbol = hashmap_get(decl->decl_struct.symbol->symbol_struct.private, &method->name);

    symbol->name = *name;
    if ((method->retType->kind == Type_Named || method->retType->kind == Type_Slice) && !cmpTT(method->retType, decl->decl_struct.symbol->type)) {
      func->params_len = method->params_len + 2;
      func->sret_vl = 1;
    } else
      func->params_len = method->params_len + 1;
    func->params = arena_alloc(arena, func->params_len * sizeof(struct IRParameter));
    func->params[0].type = IRTYPE_PTR; 
    func->params[0].vl = func->reg++;
    setCurrentDef(func->ssa, &decl->decl_struct.symbol->name, 1, func->params[0].vl, func->params[0].type, func->blocks[0], arena);

    if (func->sret_vl != -1) {
      func->params[1].type = IRTYPE_PTR;
      func->params[1].vl = func->reg++;
      func->sret_vl = func->params[1].vl;
    }

    for (int j = 1 + (func->sret_vl != -1 ? 1 : 0); j < func->params_len; j++) {
      func->params[j].type = resolveTypeIR(module, method->params[j - 1 - (func->sret_vl != -1 ? 1 : 0)].type, arena);
      func->params[j].vl = func->reg++;
      setCurrentDef(func->ssa, &method->params[j - 1 - (func->sret_vl != -1 ? 1 : 0)].name, 1, func->params[j].vl, func->params[j].type, func->blocks[0], arena);
    }

    struct MIRContext ctx = {
      module,
      func,
      func->blocks[0],
      arena
    };

    irStmt(method->body, &ctx);
    if (!func->blocks[func->blocks_len - 1]->term) {
      struct IRInstruction *inst = newInst(OPCODE_RET, NULL, 0, 0, func->blocks[func->blocks_len - 1], &ctx);
      func->blocks[func->blocks_len - 1]->term = 1;
    }
  }
}

void irGlobal(struct Decl *decl, struct IRModule *module, struct Arena *arena) {
  if (decl->kind == Decl_Variable) irVar(decl, module, arena, 0);
  else if (decl->kind == Decl_Function) irFunc(decl, module, arena, 0);

  else if (decl->kind == Decl_Public) {
    decl = decl->decl_public;
    if (decl->kind == Decl_Variable) irVar(decl, module, arena, 1);
    else if (decl->kind == Decl_Function) irFunc(decl, module, arena, 1);
    else if (decl->kind == Decl_Struct) irStruct(decl, module, arena, 1);
  }

  else if (decl->kind == Decl_Private) {
    decl = decl->decl_private;
    if (decl->kind == Decl_Variable) irVar(decl, module, arena, 0);
    else if (decl->kind == Decl_Function) irFunc(decl, module, arena, 0);
    else if (decl->kind == Decl_Struct) irStruct(decl, module, arena, 0);
  }

  else if (decl->kind == Decl_Struct) irStruct(decl, module, arena, 0);
}
