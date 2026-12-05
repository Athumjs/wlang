#pragma once

#include <utils/literal.h>
#include <stddef.h>

#define OPCODES \
  X(OPCODE_CONST, "const") \
  X(OPCODE_ADD, "add") \
  X(OPCODE_FADD, "fadd") \
  X(OPCODE_SUB, "sub") \
  X(OPCODE_FSUB, "fsub") \
  X(OPCODE_MUL, "mul") \
  X(OPCODE_FMUL, "fmul") \
  X(OPCODE_SDIV, "sdiv") \
  X(OPCODE_UDIV, "udiv") \
  X(OPCODE_FDIV, "fdiv") \
  X(OPCODE_SREM, "srem") \
  X(OPCODE_UREM, "urem") \
  X(OPCODE_FREM, "frem") \
  X(OPCODE_BIT_AND, "and") \
  X(OPCODE_BIT_XOR, "xor") \
  X(OPCODE_BIT_OR, "or") \
  X(OPCODE_BIT_SHL, "shl") \
  X(OPCODE_BIT_ASHR, "ashr") \
  X(OPCODE_BIT_LSHR, "lshr") \
  X(OPCODE_ALLOCA, "alloca") \
  X(OPCODE_STORE, "store") \
  X(OPCODE_LOAD, "load") \
  X(OPCODE_PHI, "phi") \
  X(OPCODE_BR, "br") \
  X(OPCODE_JMP, "jmp") \
  X(OPCODE_CALL, "call") \
  X(OPCODE_ICMP, "icmp") \
  X(OPCODE_FCMP, "fcmp") \
  X(OPCODE_TRUNC, "trunc") \
  X(OPCODE_ZEXT, "zext") \
  X(OPCODE_SEXT, "sext") \
  X(OPCODE_FPTRUNC, "fptrunc") \
  X(OPCODE_FPEXT, "fpext") \
  X(OPCODE_FP2UI, "fp2ui") \
  X(OPCODE_FP2SI, "fp2si") \
  X(OPCODE_UI2FP, "ui2fp") \
  X(OPCODE_SI2FP, "si2fp") \
  X(OPCODE_PTR2INT, "ptr2int") \
  X(OPCODE_SI2PTR, "si2ptr") \
  X(OPCODE_UI2PTR, "ui2ptr") \
  X(OPCODE_GEP, "gep") \
  X(OPCODE_RET, "ret")

#define IRTYPES \
  X(IRTYPE_i1, "i1") \
  X(IRTYPE_i8, "i8") \
  X(IRTYPE_i16, "i16") \
  X(IRTYPE_i32, "i32") \
  X(IRTYPE_i64, "i64") \
  X(IRTYPE_f32, "f32") \
  X(IRTYPE_f64, "f64") \
  X(IRTYPE_ptr, "ptr") \
  X(IRTYPE_void, "void")

enum IRTypes {
#define X(name, str) name,
  IRTYPES
#undef X
};

enum IRTypeKind {
  IRTYPEK_NULL,
  IRTYPEK_ARRAY,
  IRTYPEK_STRUCT,
  IRTYPEK_OTHER
};

struct IRType {
  enum IRTypeKind kind;

  union {
    enum IRTypes other;

    struct {
      size_t size;
      struct IRType *type;
    } array;

    struct {
      struct IRType *types;
      size_t types_len;
      size_t *offsets;
      size_t alignment;
      size_t size;
    } struct_;
  };
};

#define IRTYPE_NULL (struct IRType){ IRTYPEK_NULL }
#define IRTYPE_PTR (struct IRType){ .kind = IRTYPEK_OTHER, .other = IRTYPE_ptr }

enum IRCMPKind {
  CMP_INT,
  CMP_FLOAT
};

struct IRCMP {
  enum IRCMPKind kind;

  union {
    enum IRICMP {
      ICMP_Eq,
      ICMP_Ne,
      ICMP_SGt,
      ICMP_SGe,
      ICMP_SLt,
      ICMP_SLe,
      ICMP_UGt,
      ICMP_UGe,
      ICMP_ULt,
      ICMP_ULe
    } icmp;

    enum IRFCMP {
      FCMP_OEq,
      FCMP_ONe,
      FCMP_OGt,
      FCMP_OGe,
      FCMP_OLt,
      FCMP_OLe
    } fcmp;
  };
};

struct IRPhi {
  int64_t value;
  struct IRBasicBlock *block;
};

enum IRValueKind {
  Value_Int,
  Value_Long,
  Value_Char,
  Value_UInt,
  Value_ULong,
  Value_Float,
  Value_Double,
  Value_String,
  Value_Array
};

struct IRValue {
  enum IRValueKind kind;
  
  union {
    int64_t i;
    uint64_t u;
    float f;
    double d;
    struct String *s;

    struct {
      struct IRValue *elems;
      size_t elems_len;
    } a;
  };
};

struct IRCall {
  struct IROperand *args;
  size_t args_len;
  struct IROperand *operand;
  uint8_t is_extern;
};

enum IROperandKind {
  Operand_Global,
  Operand_Register,
  Operand_Constant,
  Operand_Block,
  Operand_Cmp,
  Operand_Phi,
  Operand_Type,
  Operand_Call,
  Operand_String
};

struct IROperand {
  enum IROperandKind kind;
  struct IRType op_type;

  union {
    int64_t ref;
    struct IRValue constant;
    struct IRCMP cmp;
    struct IRPhi phi;
    struct IRType type;
    struct IRCall call;
    struct String *string;
  };
};

enum IROpcode {
#define X(name, str) name,
  OPCODES
#undef X
};

struct IRInstruction {
  enum IROpcode opcode;
  struct IRType type;
  struct IRType elem_type;
  int64_t vl;
  struct IROperand *operands;
  size_t operands_len;
};

struct IRBasicBlock {
  int64_t index;
  struct IRInstruction *instructions;
  uint8_t term;
  size_t instructions_len;
  size_t instructions_cap;

  struct IRBasicBlock **prevs;
  size_t prevs_len;
  size_t prevs_cap;

  struct IRImcompletePhi {
    struct String *name;
    struct IRType type;
    int64_t index;
  } *imcomplete_phis;
  size_t imcomplete_phis_len;
  size_t imcomplete_phis_cap;

  uint8_t sealed;
  int64_t *reg;
};

struct IRParameter {
  struct IRType type;
  int64_t vl;
};

struct IRLoopContext {
  struct IRBasicBlock *breakBlock;
  struct IRBasicBlock *continueBlock;
  struct IRLoopContext *prev;
};

struct IRFunction {
  struct String *name;
  struct IRBasicBlock **blocks;
  size_t blocks_len;
  size_t blocks_cap;
  struct IRParameter *params;
  size_t params_len;
  int64_t reg;
  struct Hashmap *ssa;
  struct IRLoopContext *loop;
  uint8_t public;
  int64_t sret_vl;
};

struct IRGlobal {
  struct String *name;
  struct IRType type;
  struct IROperand value;
  uint8_t public;
  uint8_t is_extern;
};

size_t sizeOf(struct IRType *type);
size_t alignOf(struct IRType *type);
struct IRInstruction *getInst(struct IRFunction *func, int64_t vl);
