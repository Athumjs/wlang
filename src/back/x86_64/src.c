#include "x86_64.h"

void x86_64_code(struct IRGlobal *globals, size_t globals_len, struct LIRFunction *funcs, size_t funcs_len, struct Floats *floats, FILE *file, struct Arch *arch, uint8_t required_main) {
  fprintf(file, "// wlang\n");
  x86_64_globals(globals, globals_len, file);
  fprintf(file, ".section .text\n");
  if (required_main) fprintf(file, ".globl main\n");
  x86_64_functions(funcs, funcs_len, file, arch);
  if (floats->values_len > 0) fprintf(file, ".section %s\n", arch->is_windows ? ".rdata" : ".rodata");
  for (int i = 0; i < floats->values_len; i++)
    fprintf(file, "  float_%d: %s %f\n", i, floats->values[i].is_double ? ".double" : ".float", floats->values[i].value);
}
