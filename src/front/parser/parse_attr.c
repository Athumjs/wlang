#include "parser.h"
#include <string.h>

struct Attributes parseAttr(int *i, struct Tokens *tokens, struct Program *program) {
  struct Attributes attr = {0};
  CONSUME(TOKEN_AT);
  struct String str = CONSUME(IDENTIFIER).string;

  if (str.length == 9 && memcmp(str.start, "no_mangle", 9) == 0)
    attr.no_mangle = 1;

  return attr;
}
