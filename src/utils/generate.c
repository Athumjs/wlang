#include <utils/generate.h>
#include <back/backs.h>
#include <middle/mangle.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <utils/helpers.h>
#include <utils/error.h>

void copy_file(const char *src, const char *dst) {
  FILE *in = fopen(src, "rb");
  if (!in) return;
  FILE *out = fopen(dst, "wb");
  if (!out) {
    fclose(in);
    return;
  }

  char buffer[8192];
  size_t size;
  while ((size = fread(buffer, 1, sizeof(buffer), in)) > 0)
    fwrite(buffer, 1, size, out);
  fclose(in);
  fclose(out);
}

void find_cc_file(const char *filename, char *buffer, size_t size) {
  buffer[0] = '\0';
  char command[512];
#ifdef _WIN32
  snprintf(command, 512, "gcc --print-file-name=%s", filename);
#else
  snprintf(command, 512, "cc --print-file-name=%s", filename);
#endif
  FILE *file = popen(command, "r");
  if (file && fgets(buffer, size, file))
    buffer[strcspn(buffer, "\n")] = '\0';
  if (file) pclose(file);
}

char *get_runtime_path(uint8_t use_libc) {
  char *path = malloc(2048);

#ifndef _WIN32
  if (use_libc) {
    char crt1[512], crti[512];
    find_cc_file("crt1.o", crt1, 512);
    find_cc_file("crti.o", crti, 512);
    snprintf(path, 2048, "%s %s", crt1, crti);
    return path;
  }
#endif

  char exe_dir[PATH_MAX];

  if (get_exe_dir(exe_dir, sizeof(exe_dir))) {
    snprintf(path, 2048, "%s%crtw.o", exe_dir, PATH_SEP);
    if (access(path, F_OK) == 0)
      return path;
    snprintf(path, 2048, "%s%c..%clib%cwlang%crtw.o", exe_dir, PATH_SEP, PATH_SEP, PATH_SEP, PATH_SEP);
    if (access(path, F_OK) == 0)
      return path;
  }

  snprintf(path, 2048, "./build/rtw.o");
  return path;
}

void find_dynamic_linker(char *buffer, size_t size) {
  buffer[0] = '\0';
  FILE *file = popen("cc -### -xc /dev/null 2>&1 | tr ' ' '\\n' | grep -A1 '^-dynamic-linker$' | tail -n1 | tr -d '\"'", "r");
  if (file && fgets(buffer, size, file))
    buffer[strcspn(buffer, " \t\r\n")] = '\0';
  if (file) pclose(file);
}

void generate_executable(struct Modules *modules, struct Arena *arena) {
  char **objs_name = malloc(modules->length * sizeof(char *));
  size_t objs_name_len = 0;

  for (size_t i = 0; i < modules->length; i++) {
    struct Module *module = modules->loads[i];

    char *name = arena_alloc(arena, strlen(module->filename) + 1);
    strcpy(name, module->filename);
    char *last_dot = strrchr(name, '.');
    if (last_dot != NULL)
      *last_dot = '\0';
    for (int i = 0; name[i] != '\0'; i++)
      if (name[i] == '.' || name[i] == '/' || name[i] == '\\' || name[i] == ':' || name[i] == '-') name[i] = '_';

    struct IRModule ir = {
      .name = name,
      .globals = arena_alloc(arena, sizeof(struct IRGlobal)),
      .globals_cap = 1,
      .globals_len = 0,
      .functions = arena_alloc(arena, sizeof(struct IRFunction)),
      .functions_cap = 1,
      .functions_len = 0
    };

    resolveMangle(name, module->table->program);
    loweringAST(module->table->program, &ir, modules->args->show_mir);
    char *obj_name = backs(&ir, module->table->program, modules->folder_name, modules->args->only_asm, i == (modules->length - 1) && modules->args->show_lir, !modules->args->no_entry);

    if (modules->args->only_asm || modules->args->only_obj) {
      copy_file(obj_name, modules->args->output_file);
      free(obj_name);
      free(objs_name);
      return;
    }

    objs_name[objs_name_len++] = obj_name;
  }

  char *path = NULL;
  if (!modules->args->no_runtime)
    path = get_runtime_path(modules->args->use_libc);

  char libc_end[2048] = "";
#ifdef _WIN32
  char exe_dir[PATH_MAX] = ".";
  get_exe_dir(exe_dir, sizeof(exe_dir));
  char kernel32[PATH_MAX];
  find_cc_file("libkernel32.a", kernel32, sizeof(kernel32));

  if (modules->args->use_libc) {
    char msvcrt[PATH_MAX];
    find_cc_file("libmsvcrt.a", msvcrt, sizeof(msvcrt));
    snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\" \"%s\"", exe_dir, exe_dir, msvcrt, kernel32);
  }

  else if (!modules->args->no_runtime)
    snprintf(libc_end, sizeof(libc_end), "-L\"%s\" -L\"%s\\..\\lib\\wlang\" \"%s\"", exe_dir, exe_dir, kernel32);
#else
  if (modules->args->use_libc) {
    char dyn_linker[512];
    find_dynamic_linker(dyn_linker, sizeof(dyn_linker));

    if (!modules->args->no_runtime) {
      char crtn[512];
      find_cc_file("crtn.o", crtn, 512);
      snprintf(libc_end, sizeof(libc_end), "-lc %s --dynamic-linker %s", crtn, dyn_linker);
    } else snprintf(libc_end, sizeof(libc_end), "-lc --dynamic-linker %s", dyn_linker);
  }
#endif

  const char *rt_str = path ? path : "";
  int len = strlen("ld -s -o ") + strlen(rt_str) + strlen(modules->args->output_file) + strlen(libc_end) + 16; 

  for (size_t i = 0; i < objs_name_len; i++)
    len += strlen(objs_name[i]) + 3;

  for (size_t i = 0; i < modules->args->obj_files_len; i++)
    len += strlen(modules->args->obj_files[i]) + 1;

  for (size_t i = 0; i < modules->args->libs_path_len; i++)
    len += strlen(modules->args->libs_path[i]) + 3;

  for (size_t i = 0; i < modules->args->libs_len; i++)
    len += strlen(modules->args->libs[i]) + 3;

  char *command = malloc(len);

#ifdef _WIN32
  if (path)
    snprintf(command, len, "ld -s -o \"%s\" \"%s\" ", modules->args->output_file, rt_str);
  else snprintf(command, len, "ld -s -o \"%s\" ", modules->args->output_file);
#else
  snprintf(command, len, "ld -s -o %s %s ", modules->args->output_file, rt_str);
#endif

  for (size_t i = 0; i < objs_name_len; i++) {
    strcat(command, "\"");
    strcat(command, objs_name[i]);
    strcat(command, "\" ");
    free(objs_name[i]);
  }

  for (size_t i = 0; i < modules->args->obj_files_len; i++) {
    strcat(command, modules->args->obj_files[i]);
    strcat(command, " ");
  }

  for (size_t i = 0; i < modules->args->libs_path_len; i++) {
    strcat(command, "-L");
    strcat(command, modules->args->libs_path[i]);
    strcat(command, " ");
  }

  for (size_t i = 0; i < modules->args->libs_len; i++) {
    strcat(command, "-l");
    strcat(command, modules->args->libs[i]);
    strcat(command, " ");
  }

  strcat(command, libc_end);

#ifdef _WIN32
  char *win_cmd = malloc(strlen(command) + 4);
  sprintf(win_cmd, "\"%s\"", command);
  int status = system(win_cmd);
  if (status != 0)
    errorGeneric("linker failed.");
  free(win_cmd);
#else
  int status = system(command);
  if (status != 0)
    errorGeneric("linker failed.");
#endif

  free(command);
  if (path) free(path);
  free(objs_name);
  free(modules->args->libs);
  free(modules->args->libs_path);
  free(modules->args->include_paths);
}
