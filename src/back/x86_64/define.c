#include "../backs.h"

static void define(struct Arch *arch) {
  static struct Register regs[32] = {
//  rax        rbx        rcx        rdx
    {0, 0, 8}, {1, 0, 8}, {2, 0, 8}, {3, 0, 8},
//  rsi        rdi        rbp        rsp
    {4, 0, 8}, {5, 0, 8}, {6, 1, 8}, {7, 1, 8},
//  r8         r9         r10         r11
    {8, 0, 8}, {9, 0, 8}, {10, 0, 8}, {11, 0, 8},
//  r12         r13         r14         r15
    {12, 0, 8}, {13, 0, 8}, {14, 0, 8}, {15, 0, 8},
//  xmm0        xmm1        xmm2        xmm3
    {16, 0, 8}, {17, 0, 8}, {18, 0, 8}, {19, 0, 8},
//  xmm4        xmm5        xmm6        xmm7
    {20, 0, 8}, {21, 0, 8}, {22, 0, 8}, {23, 0, 8},
//  xmm8        xmm9        xmm10       xmm11
    {24, 0, 8}, {25, 0, 8}, {26, 0, 8}, {27, 0, 8},
//  xmm12       xmm13       xmm14       xmm15
    {28, 0, 8}, {29, 0, 8}, {30, 0, 8}, {31, 0, 8},
  };

  static const int64_t args[14] = {5, 4, 3, 2, 8, 9, 16, 17, 18, 19, 20, 21, 22, 23};
  static const int64_t callee_saved[5] = {1, 12, 13, 14, 15};

  *arch = (struct Arch){
    .registers = regs,
    .iregisters_len = 16,
    .fregisters_len = 16,

    .arg_registers = args,
    .arg_iregisters_len = 6,
    .arg_fregisters_len = 8,

    .callee_saved_registers = callee_saved,
    .callee_saved_iregisters_len = 5,
    .callee_saved_fregisters_len = 0,

    .is_3_operands = 0,
    .is_windows = 0,

    .ret_iregister = 0,
    .ret_fregister = 16,
    .stack_top_register = 7,
    .stack_base_register = 6,
    .inst_register = 100,
    .div_register = 0,
    .rem_register = 3,
    .shift_register = 2,
    .tmp_iregister = 10,
    .tmp_fregister = 30
  };
}

static void windows_define(struct Arch *arch) {
  static struct Register regs[32] = {
//  rax        rbx        rcx        rdx
    {0, 0, 8}, {1, 0, 8}, {2, 0, 8}, {3, 0, 8},
//  rsi        rdi        rbp        rsp
    {4, 0, 8}, {5, 0, 8}, {6, 1, 8}, {7, 1, 8},
//  r8         r9         r10         r11
    {8, 0, 8}, {9, 0, 8}, {10, 0, 8}, {11, 0, 8},
//  r12         r13         r14         r15
    {12, 0, 8}, {13, 0, 8}, {14, 0, 8}, {15, 0, 8},
//  xmm0        xmm1        xmm2        xmm3
    {16, 0, 8}, {17, 0, 8}, {18, 0, 8}, {19, 0, 8},
//  xmm4        xmm5        xmm6        xmm7
    {20, 0, 8}, {21, 0, 8}, {22, 0, 8}, {23, 0, 8},
//  xmm8        xmm9        xmm10       xmm11
    {24, 0, 8}, {25, 0, 8}, {26, 0, 8}, {27, 0, 8},
//  xmm12       xmm13       xmm14       xmm15
    {28, 0, 8}, {29, 0, 8}, {30, 0, 8}, {31, 0, 8},
  };

  static const int64_t args[8] = {2, 3, 8, 9, 16, 17, 18, 19};
  static const int64_t callee_saved[17] = {1, 4, 5, 12, 13, 14, 15, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};

  *arch = (struct Arch){
    .registers = regs,
    .iregisters_len = 16,
    .fregisters_len = 16,

    .arg_registers = args,
    .arg_iregisters_len = 4,
    .arg_fregisters_len = 4,

    .callee_saved_registers = callee_saved,
    .callee_saved_iregisters_len = 7,
    .callee_saved_fregisters_len = 10,

    .is_3_operands = 0,
    .is_windows = 1,

    .ret_iregister = 0,
    .ret_fregister = 16,
    .stack_top_register = 7,
    .stack_base_register = 6,
    .inst_register = 100,
    .div_register = 0,
    .rem_register = 3,
    .shift_register = 2,
    .tmp_iregister = 10,
    .tmp_fregister = 30
  };
}

void x86_64_define(struct Arch *arch) {
#ifdef _WIN32
  windows_define(arch);
#else
  define(arch);
#endif
}
