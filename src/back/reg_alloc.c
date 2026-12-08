#include "backs.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

int cmp_intervals_start(const void *x, const void *y) {
  return (*(struct Interval **)x)->start - (*(struct Interval **)y)->start;
}

void actives_clean(struct Interval **actives, size_t *actives_len, struct Interval *interval, uint8_t *free_regs) {
  for (size_t i = 0; i < *actives_len; i++) {
    if (actives[i]->end >= interval->start) continue;
    free_regs[actives[i]->reg] = 1;
    actives[i] = actives[*actives_len - 1];
    (*actives_len)--;
    i--;
  }
}

uint8_t has_conflict(struct Fixed *fixeds, int64_t reg, struct Interval *interval) {
  struct Range *r = fixeds[reg].top;
  while (r != NULL) {
    if (interval->start <= r->end && r->start <= interval->end) return 1;
    r = r->next;
  }
  return 0;
}

void alloc_ireg(struct Interval **actives, size_t *actives_len, struct Interval *interval, struct Fixed *fixeds, uint8_t *free_regs, size_t regs_len, size_t *stack_size, uint64_t *saved_regs, struct Arch *arch) { 
  if (interval->crosses_call) {
    for (size_t i = 0; i < arch->callee_saved_iregisters_len; i++) {
      int64_t reg = arch->callee_saved_registers[i];
      if (!free_regs[reg]) continue;
      if (has_conflict(fixeds, reg, interval)) continue;
      free_regs[reg] = 0;
      interval->reg = reg;
      actives[(*actives_len)++] = interval;
      *saved_regs |= (1ULL << reg);
      return;
    }
    interval->reg = -1;
    *stack_size += 8;
    interval->spill_slot = *stack_size;
    return;
  }

  for (size_t i = 0; i < regs_len; i++) {
    if (!free_regs[i]) continue;
    if (has_conflict(fixeds, i, interval)) continue;
    free_regs[i] = 0;
    interval->reg = i;
    actives[(*actives_len)++] = interval;
    for (int j = 0; j < arch->callee_saved_iregisters_len; j++) {
      int64_t reg = arch->callee_saved_registers[j];
      if (reg != i) continue;
      *saved_regs |= (1ULL << reg);
    }
    return;
  }

  struct Interval *spill = interval;
  int spill_index = -1;

  for (size_t i  = 0; i < *actives_len; i++) {
    if (actives[i]->end <= spill->end) continue;
    if (actives[i]->is_float) continue;
    spill = actives[i];
    spill_index = i;
  }

  if (spill != interval) {
    interval->reg = spill->reg;
    spill->reg = -1;
    *stack_size += 8;
    spill->spill_slot = *stack_size;
    actives[spill_index] = interval;
  } else {
    interval->reg = -1;
    *stack_size += 8;
    interval->spill_slot = *stack_size;
  }
}

void alloc_freg(struct Interval **actives, size_t *actives_len, struct Interval *interval, struct Fixed *fixeds, uint8_t *free_regs, size_t iregs_len, size_t fregs_len, size_t *stack_size, uint64_t *saved_regs, struct Arch *arch) {
  if (interval->crosses_call) {
    interval->reg = -1;
    *stack_size += 8;
    interval->spill_slot = *stack_size;
    return;
  }

  for (size_t i = iregs_len; i < iregs_len + fregs_len; i++) {
    if (!free_regs[i]) continue;
    if (has_conflict(fixeds, i, interval)) continue;
    free_regs[i] = 0;
    interval->reg = i;
    actives[(*actives_len)++] = interval;
    for (int j = 0; j < arch->callee_saved_fregisters_len; j++) {
      int64_t reg = arch->callee_saved_registers[j + arch->callee_saved_iregisters_len];
      if (reg != i) continue;
      *saved_regs |= (1ULL << reg);
    }
    return;
  }

  struct Interval *spill = interval;
  int spill_index = -1;

  for (size_t i  = 0; i < *actives_len; i++) {
    if (actives[i]->end <= spill->end) continue;
    if (!actives[i]->is_float) continue;
    spill = actives[i];
    spill_index = i;
  }

  if (spill != interval) {
    interval->reg = spill->reg;
    spill->reg = -1;
    *stack_size += 8;
    spill->spill_slot = *stack_size;
    actives[spill_index] = interval;
  } else {
    interval->reg = -1;
    *stack_size += 8;
    interval->spill_slot = *stack_size;
  }
}

struct LIRInstruction *add_inst(enum LIROpcodes opcode, size_t operands_len, struct LIRBasicBlocks *block, struct Arena *arena, int64_t index) {
  if (block->instructions_len == block->instructions_cap) {
    size_t oldCap = block->instructions_cap;
    block->instructions_cap *= 2;
    struct LIRInstruction *temp = arena_alloc(arena, block->instructions_cap * sizeof(struct LIRInstruction));
    memcpy(temp, block->instructions, oldCap * sizeof(struct LIRInstruction));
    block->instructions = temp;
  }

  memmove(&block->instructions[index + 1], &block->instructions[index], (block->instructions_len - index) * sizeof(struct LIRInstruction));
  block->instructions[index] = (struct LIRInstruction){
    opcode,
    0,
    arena_alloc(arena, operands_len * sizeof(struct LIROperand)),
    0,
    0
  };
  block->instructions_len++;
  return &block->instructions[index];
}

void register_allocation(struct Live *live, struct LIRFunction *func, struct Arch *arch, struct Arena *arena) {
  if (live->length == 0) return;
  struct Interval *intervals[live->length];
  for (int i = 0; i < live->length; i++)
    intervals[i] = &live->intervals[i];
  qsort(intervals, live->length, sizeof(struct Interval *), cmp_intervals_start);

  uint8_t *free_regs = malloc((arch->iregisters_len + arch->fregisters_len) * sizeof(uint8_t));

  for (size_t i = 0; i < arch->iregisters_len + arch->fregisters_len; i++)
    free_regs[i] = !arch->registers[i].reserve;

  struct Interval **actives = calloc(arch->iregisters_len + arch->fregisters_len, sizeof(struct Interval *));
  size_t actives_len = 0;
  
  for (int i = 0; i < live->length; i++) {
    actives_clean(actives, &actives_len, intervals[i], free_regs); 
    if (intervals[i]->start == INT_MAX) continue;

    if (intervals[i]->is_float)
      alloc_freg(actives, &actives_len, intervals[i], live->fixeds, free_regs, arch->iregisters_len, arch->fregisters_len, &func->stack_size, &func->saved_regs, arch);
    else alloc_ireg(actives, &actives_len, intervals[i], live->fixeds, free_regs, arch->iregisters_len, &func->stack_size, &func->saved_regs, arch); 
  }

  for (int i = 0; i < func->blocks_len; i++) {
    for (int j = 0; j < func->blocks[i].instructions_len; j++) {
      struct LIRInstruction *inst = &func->blocks[i].instructions[j];
      for (int k = 0; k < inst->operands_len; k++) {
        struct LIROperand *operand = &inst->operands[k];
        if (operand->kind == LIR_Address) {
          if (operand->mem.is_base_vreg) {
            struct Interval *interval = &live->intervals[operand->mem.base_reg];
            if (interval->reg != -1) {
              operand->mem.base_reg = interval->reg;
              operand->mem.is_base_vreg = 0;
            } else {
              struct LIRInstruction *op = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j);
              op->operands[op->operands_len++] = (struct LIROperand){
                .kind = LIR_Address,
                .mem.base_reg = arch->stack_base_register,
                .mem.is_base_vreg = 0,
                .mem.index_reg = -1,
                .mem.is_index_vreg = 0,
                .mem.disp = -interval->spill_slot,
                .mem.scale = 0,
                .size = 8
              };
              op->operands[op->operands_len++] = (struct LIROperand){
                .kind = LIR_Register,
                .reg = arch->tmp_iregister,
                .size = 8
              };
              operand->mem.base_reg = arch->tmp_iregister;
              operand->mem.is_base_vreg = 0;
            }
          } 
          if (operand->mem.index_reg == -1) continue;
          if (!operand->mem.is_index_vreg) continue;
          struct Interval *interval = &live->intervals[operand->mem.index_reg];
          if (interval->reg != -1) {
            operand->mem.index_reg = interval->reg;
            operand->mem.is_index_vreg = 0;
          } else {
            struct LIRInstruction *op = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j);
            op->operands[op->operands_len++] = (struct LIROperand){
              .kind = LIR_Address,
              .mem.base_reg = arch->stack_base_register,
              .mem.is_base_vreg = 0,
              .mem.index_reg = -1,
              .mem.is_index_vreg = 0,
              .mem.disp = -interval->spill_slot,
              .mem.scale = 0,
              .size = 8
            };
            op->operands[op->operands_len++] = (struct LIROperand){
              .kind = LIR_Register,
              .reg = arch->tmp_iregister,
              .size = 8
            };
            operand->mem.index_reg = arch->tmp_iregister;
            operand->mem.is_index_vreg = 0;
          }
          continue;
        }

        if (operand->kind != LIR_Vreg) continue;
        struct Interval *interval = &live->intervals[operand->reg];
        if (interval->reg != -1) {
          operand->kind = LIR_Register;
          operand->reg = interval->reg;
        } else {
          operand->kind = LIR_Address;
          operand->mem.base_reg = arch->stack_base_register;
          operand->mem.is_base_vreg = 0;
          operand->mem.index_reg = -1;
          operand->mem.is_index_vreg = 0;
          operand->mem.disp = -interval->spill_slot;
          operand->mem.scale = 0;
        }
      }

      if (inst->operands_len != 2) continue;

      if (inst->opcode != LIR_COPY && (inst->operands[0].kind == LIR_Float || inst->operands[0].is_float || inst->opcode == LIR_CVT) && (inst->operands[1].kind == LIR_Global || inst->operands[1].kind == LIR_Address)) {
        uint8_t is_float = (inst->opcode == LIR_CVT) ?
          inst->operands[1].is_float :
          inst->operands[0].is_float;
        struct LIRInstruction *cp = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j);
        cp->operands[cp->operands_len++] = func->blocks[i].instructions[j + 1].operands[1];
        cp->operands[0].is_float = is_float;
        cp->operands[cp->operands_len++] = (struct LIROperand){
          .kind = LIR_Register,
          .reg = is_float ? arch->tmp_fregister : arch->tmp_iregister,
          .is_float = is_float,
          .size = cp->operands[0].size
        };
        func->blocks[i].instructions[j + 1].operands[1] = cp->operands[1];
        j++;
        struct LIRInstruction *cp2 = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j + 1);
        cp2->operands[cp2->operands_len++] = cp->operands[1];
        cp2->operands[cp2->operands_len++] = cp->operands[0];
        j++;
        continue;
      }

      if (inst->opcode == LIR_LOAD) {
        if (inst->operands[1].kind == LIR_Address) {
          struct LIRInstruction *cp = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j + 1);
          cp->operands[cp->operands_len++] = (struct LIROperand){
            .kind = LIR_Register,
            .reg = arch->tmp_iregister,
            .size = 8
          };
          cp->operands[cp->operands_len++] = func->blocks[i].instructions[j].operands[1];
          func->blocks[i].instructions[j].operands[1] = cp->operands[0];
          j++;
        }
        continue;
      }

      if ((inst->operands[0].kind != LIR_Address && inst->operands[0].kind != LIR_Global && inst->operands[0].kind != LIR_Float) ||
          (inst->operands[1].kind != LIR_Address && inst->operands[1].kind != LIR_Global && inst->operands[1].kind != LIR_Float))
        continue;
      struct LIRInstruction *cp = add_inst(LIR_COPY, 2, &func->blocks[i], arena, j);
      cp->operands[cp->operands_len++] = func->blocks[i].instructions[j + 1].operands[0];
      cp->operands[0].is_float = func->blocks[i].instructions[j + 1].operands[0].is_float;
      cp->operands[cp->operands_len++] = (struct LIROperand){
        .kind = LIR_Register,
        .reg = cp->operands[0].is_float ? arch->tmp_fregister : arch->tmp_iregister,
        .size = cp->operands[0].size
      };
      cp->operands[1].is_float = func->blocks[i].instructions[j + 1].operands[1].is_float;
      func->blocks[i].instructions[j + 1].operands[0] = cp->operands[1];
      j++;
    }
  }

  free(free_regs);
  free(actives);
}
