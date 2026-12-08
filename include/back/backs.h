#pragma once

#include <middle/irgen.h>

struct Register {
  int64_t id;
  uint8_t reserve;
  uint8_t size;
};

struct Arch {
  const struct Register *registers;
  size_t iregisters_len;
  size_t fregisters_len;

  const int64_t *arg_registers;
  size_t arg_iregisters_len;
  size_t arg_fregisters_len;

  const int64_t *callee_saved_registers;
  size_t callee_saved_iregisters_len;
  size_t callee_saved_fregisters_len;

  uint8_t is_3_operands;
  uint8_t is_windows;

  int64_t ret_iregister;
  int64_t ret_fregister;
  int64_t stack_top_register;
  int64_t stack_base_register;
  int64_t inst_register;
  int64_t div_register;
  int64_t rem_register;
  int64_t shift_register;
  int64_t tmp_iregister;
  int64_t tmp_fregister;
};

char *backs(struct IRModule *ir, struct Program *program, const char *folder_name, uint8_t only_asm, uint8_t show_lir, uint8_t required_main);
