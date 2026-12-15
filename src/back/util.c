#include "backs.h"
#include <utils/error.h>
#include <utils/helpers.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #include <direct.h>
  #include <io.h>
  #define F_OK 0
  #define access _access
  #define popen _popen
  #define pclose _pclose
  #define PATH_SEP '\\'
#else
  #define PATH_SEP '/'
#endif

FILE *create_as(const char *folder_name, const char *filename, char **name, int *name_len) {
  const char *s1 = strrchr(filename, '/');
  const char *s2 = strrchr(filename, '\\');
  const char *lastslash = (s1 && s2) ? (s1 > s2 ? s1 : s2) : (s1 ? s1 : s2);
  lastslash = (lastslash != NULL) ? lastslash + 1 : filename;
  char *lastdot = strrchr(lastslash, '.');
  if (lastdot != NULL)
    *name_len = lastdot - lastslash;
  else *name_len = strlen(lastslash);
  int len = strlen(folder_name) + *name_len + 6;
  char *path = malloc(len);
  snprintf(path, len, "%s%c%.*s.s", folder_name, PATH_SEP, *name_len, lastslash);
  FILE *file = fopen(path, "w");
  *name = (char *)lastslash;
  free(path);
  return file;
}

char *run_assembler(const char *folder_name, const char *name, int name_len, FILE *file) {
  int obj_len = strlen(folder_name) + name_len + 6;
  char *obj_name = malloc(obj_len);
  snprintf(obj_name, obj_len, "%s%c%.*s.o", folder_name, PATH_SEP, name_len, name);
  int len = strlen("as -o ") + obj_len + strlen(folder_name) + name_len + 16;
  char *command = malloc(len);
#ifdef _WIN32
  snprintf(command, len, "\"as -o \"%s\" \"%s%c%.*s.s\"\"", obj_name, folder_name, PATH_SEP, name_len, name);
#else
  snprintf(command, len, "as -o \"%s\" \"%s%c%.*s.s\"", obj_name, folder_name, PATH_SEP, name_len, name);
#endif
  int status = system(command);
  if (status != 0)
    errorGeneric("assembler failed.");
  free(command);
  return obj_name;
}

struct FindInst findInst(struct IRFunction *func, int64_t vl) {
    for (int i = 0; i < func->blocks_len; i++) {
    for (int j = 0; j < func->blocks[i]->instructions_len; j++) {
      if (func->blocks[i]->instructions[j].vl != vl) continue;
      return (struct FindInst){
        i,
        j
      };
    }
  }
  return (struct FindInst){
    -1,
    -1
  };
}

struct Successors get_successors(struct IRBasicBlock *block) {
  struct Successors sucs = {0};
  struct IRInstruction *last_inst = &block->instructions[block->instructions_len - 1];

  if (last_inst->opcode == OPCODE_BR) {
    sucs.blocks = malloc(2 * sizeof(int64_t));
    sucs.length = 2;
    sucs.blocks[0] = last_inst->operands[1].ref;
    sucs.blocks[1] = last_inst->operands[2].ref;
  } else if (last_inst->opcode == OPCODE_JMP) {
    sucs.blocks = malloc(sizeof(int64_t));
    sucs.length = 1;
    sucs.blocks[0] = last_inst->operands[0].ref;
  }

  return sucs;
}
