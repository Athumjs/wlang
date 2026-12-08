#pragma once

#include <front/semantic.h>

struct Flow {
  uint8_t next;
  uint8_t return_;
  uint8_t break_;
  uint8_t continue_;
};

// expr/binary.c
struct Symbol *resolveExprAssign(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprTernary(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprLogical(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprCompare(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprBinary(struct SymbolTable *table, struct Expr *expr);

// expr/unary.c
struct Symbol *resolveExprCast(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprUnary(struct SymbolTable *table, struct Expr *expr);

// expr/postfix.c
struct Symbol *resolveExprCall(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprMember(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprIndex(struct SymbolTable *table, struct Expr *expr);

// expr/primary.c
struct Symbol *resolveExprCallback(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprStruct(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprArray(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprThis(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprTemplate(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprIdentifier(struct SymbolTable *table, struct Expr *expr);
struct Symbol *resolveExprNamespace(struct SymbolTable *table, struct Expr *expr);

// symbols.c
void resolveSymbols(struct SymbolTable *table);
void resolveDecl(struct SymbolTable *table, struct Decl *decl);

// imports.c
void resolveImports(struct SymbolTable *table);
void resolveUsing(struct SymbolTable *table, struct Decl *decl);

// stmt.c
void resolveStmt(struct SymbolTable *table, struct Stmt *stmt);

// scopes.c
void resolveScopes(struct SymbolTable *table);

// mangle.c
void resolveMangle(struct SymbolTable *table);

// types/stmt.c
struct Flow typeStmt(struct SymbolTable *table, struct Stmt *stmt);

// types/decl.c
void typeDecl(struct SymbolTable *table, struct Decl *decl);

// types/types.c
void resolveTypes(struct SymbolTable *table);

// types/expr/binary.c
struct Type *typeExprAssign(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprTernary(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprLogical(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprCompare(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprBinary(struct SymbolTable *table, struct Expr *expr);

// types/expr/unary.c
struct Type *typeExprCast(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprUnary(struct SymbolTable *table, struct Expr *expr);

// types/expr/postfix.c
struct Type *typeExprCall(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprMember(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprIndex(struct SymbolTable *table, struct Expr *expr);

// types/expr/primary.c
struct Type *typeExprCallback(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprStruct(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprArray(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprLiteral(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprTemplate(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprThis(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprIdentifier(struct SymbolTable *table, struct Expr *expr);
struct Type *typeExprSizeof(struct SymbolTable *table, struct Expr *expr);
