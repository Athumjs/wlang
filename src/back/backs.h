#pragma once

#include <back/backs.h>
#include <back/lir.h>
#include <stdio.h>

struct Floats {
  struct Float {
    uint8_t is_double;
    double value;
  } *values;
  size_t values_len;
  size_t values_cap;
};

// backs
void x86_64_linux_define(struct Arch *arch);
void x86_64_linux_code(struct IRGlobal *globals, size_t globals_len, struct LIRFunction *funcs, size_t funcs_len, struct Floats *floats, FILE *file, struct Arch *arch, uint8_t required_main);

// lir
void lirgen(struct LIRFunction *func, struct Arch *arch, struct IRFunction *irfunc, struct Arena *arena, struct Floats *floats);
void showLIR(struct LIRFunction *funcs, size_t funcs_len);

// ssa_destruction.c
void ssa_destruction(struct IRFunction *func, struct Arena *arena);

// post_order.c
void post_order(struct IRFunction *func, struct Arena *arena);

struct Interval {
  int64_t reg;
  int start, end;
  int64_t spill_slot;
  uint8_t crosses_call;
  uint8_t is_float;
};

struct Range {
  int start, end;
  struct Range *next;
};

struct Fixed {
  struct Range *top;
  struct Range *base;
};

struct Live {
  struct Interval *intervals;
  size_t length;
  struct Fixed *fixeds;
};

// liveness.c
void liveness(struct Live *live, struct Arch *arch, struct LIRFunction *func, struct Arena *arena);

// reg_alloc.c
void register_allocation(struct Live *live, struct LIRFunction *func, struct Arch *arch, struct Arena *arena);

struct FindInst {
  int64_t block_index;
  int64_t inst_index;
};

struct Successors {
  int64_t *blocks;
  size_t length;
};

// util.c
FILE *create_as(const char *folder_name, const char *filename, char **name, int *name_len);
char *run_assembler(const char *folder_name, const char *name, int name_len, FILE *file);
struct FindInst findInst(struct IRFunction *func, int64_t vl);
struct Successors get_successors(struct IRBasicBlock *block);
