#include <utils/modules.h>
#include <utils/generate.h>
#include <utils/args.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <utils/helpers.h>

char *create_temp_dir() {
#ifdef _WIN32
  char temp_base[MAX_PATH];
  GetTempPathA(MAX_PATH, temp_base);
  char *dir = malloc(MAX_PATH);
  snprintf(dir, MAX_PATH, "%swl-XXXXXX", temp_base);
  if (_mktemp_s(dir, MAX_PATH) != 0) return NULL;
  _mkdir(dir);
  return dir;
#else
  char *dir = malloc(strlen("/tmp/wl-XXXXXX") + 1);
  strcpy(dir, "/tmp/wl-XXXXXX");
  if (mkdtemp(dir) == NULL) return NULL;
  return dir;
#endif
}

void remove_tmp_dir(const char *dir) {
  if (!dir) return;
  char filepath[1024];

#ifdef _WIN32
  char search_path[1024];
  snprintf(search_path, sizeof(search_path), "%s\\*", dir);

  WIN32_FIND_DATAA fd;
  HANDLE hFind = FindFirstFileA(search_path, &fd);
  if (hFind != INVALID_HANDLE_VALUE) {
    do {
      if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
      snprintf(filepath, sizeof(filepath), "%s\\%s", dir, fd.cFileName);
      remove(filepath); // Função padrão ISO C!
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
  }
  _rmdir(dir);
#else
  DIR *d = opendir(dir);
  if (d) {
    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
      if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
      snprintf(filepath, sizeof(filepath), "%s/%s", dir, entry->d_name);
      remove(filepath);
    }
    closedir(d);
  }
  rmdir(dir);
#endif
}

static char *global_tmp_dir = NULL;

void clean_tmp() {
  if (!global_tmp_dir) return;
  remove_tmp_dir(global_tmp_dir);
  free(global_tmp_dir);
}

int main(int argc, char **argv) {
  struct Arena arena;
  arena.current = arenaBlock_create(4096);
  struct Args *args = resolveArgs(argc, argv, &arena);

  struct Modules modules = {
      .exports = hashmap_new(&arena, 8),
      .folder_name = create_temp_dir(),
      .args = args,
      .loads = arena_alloc(&arena, sizeof(struct Module *)),
      .capacity = 1,
      .length = 0
  };

  global_tmp_dir = modules.folder_name;
  atexit(clean_tmp);
  load_module(&modules, &arena, args->input_file, !args->no_entry);
  generate_executable(&modules, &arena);
  arena_destroy(&arena);
  return 0;
}
