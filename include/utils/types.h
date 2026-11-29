#pragma once
#include <utils/arena.h>
#include <utils/literal.h>

struct SymbolTable;

#define PRIMITIVE_TYPES \
  X(Primitive_Byte, "byte") \
  X(Primitive_Ubyte, "ubyte") \
  X(Primitive_Short, "short") \
  X(Primitive_Ushort, "ushort") \
  X(Primitive_Integer, "int") \
  X(Primitive_Uinteger, "uint") \
  X(Primitive_Long, "long") \
  X(Primitive_Ulong, "ulong") \
  X(Primitive_Float, "float") \
  X(Primitive_Double, "double") \
  X(Primitive_Char, "char") \
  X(Primitive_Boolean, "bool") \
  X(Primitive_Void, "void")

enum TypeKind {
  Type_Auto,
  Type_Primitive,
  Type_Named,
  Type_Namespace,
  Type_Enum,
  Type_Array,
  Type_Pointer,
  Type_Function,
  Type_Typeof,
  Type_Slice
};

enum PrimitiveType {
#define X(name, str) name,
  PRIMITIVE_TYPES
#undef X
};

struct Type {
  enum TypeKind kind;
  int line;
  int column;

  union {
    struct {
      enum PrimitiveType type;
      uint8_t is_constant;
    } type_primitive;

    struct {
      struct Type *base;
      struct Expr *expr;
      int64_t expr_resolved;
      uint8_t is_string;
    } type_array;
    
    struct {
      struct Type *base;
    } type_pointer;

    struct {
      struct Type *retType;
      struct Type **params;
      size_t params_len;
      size_t params_cap;
      uint8_t is_variadic;
    } type_function;

    struct {
      struct String name;
      struct Symbol *symbol;
      struct Type *type;
    } type_enum;

    struct {
      struct Expr *expr;
      struct Type *type;
    } type_typeof;

    struct {
      struct String *parts;
      size_t parts_len;
      size_t parts_cap;
    } type_namespace;

    struct {
      struct String name;
      struct Symbol *symbol;
    } type_named;

    struct Type *type_slice;
  };
};

struct String getType(struct Type *type, struct Arena *arena);
uint8_t arrayIsConstant(struct SymbolTable *table, struct Expr *expr, size_t *value);
uint8_t cmpTT(struct Type *t1, struct Type *t2);
uint8_t cmpTP(struct Type *t1, enum PrimitiveType t2);
void resolveType(struct SymbolTable *table, struct Type **type);
