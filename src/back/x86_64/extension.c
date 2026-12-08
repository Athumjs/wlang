#include "x86_64.h"

void x86_64_extension(uint64_t ext, uint8_t size, FILE *file) {
  switch (ext) {
    case 0:
      fprintf(file, "  %s\n", size == 8 ? "cqto" : "cltd");
  };
}
