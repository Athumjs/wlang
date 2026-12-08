#include "x86_64.h"
#include <stdlib.h>
#include <inttypes.h>

void x86_64_operand(struct LIROperand *operand, FILE *file) {
  if (operand->kind == LIR_Immediate)
    fprintf(file, "$%" PRId64, operand->imm);
  else if (operand->kind == LIR_Register) {
    if (operand->size > 1 && operand->size % 2 != 0)
      fprintf(file, "%%%s", reg_names[operand->reg][8]);
    else fprintf(file, "%%%s", reg_names[operand->reg][operand->size]);
  }

  else if (operand->kind == LIR_Address || operand->kind == LIR_Float) {
    if (operand->kind == LIR_Float)
      fprintf(file, "float_%" PRId64, operand->mem.disp);
    else if (operand->kind == LIR_Global)
      fprintf(file, "g%" PRId64, operand->mem.disp);
    else if (operand->mem.disp != 0)
      fprintf(file, "%" PRId64, operand->mem.disp);

    if (operand->mem.base_reg == 100) fprintf(file, "(%%rip");
    else fprintf(file, "(%%%s", reg_names[operand->mem.base_reg][8]);

    if (operand->mem.index_reg != -1) {
      fprintf(file, ", %%%s", reg_names[operand->mem.index_reg][8]);

      if (operand->mem.scale > 1)
        fprintf(file, ", %d", operand->mem.scale);
    }

    fprintf(file, ")");
  }

  else if (operand->kind == LIR_Label || operand->kind == LIR_Global) {
    fprintf(file, "%s", operand->label);

    if (operand->kind == LIR_Global)
      fprintf(file, "(%%rip)");

    free(operand->label);
  }
}
