@no_mangle
extern const __wlang_argc: ulong;
@no_mangle
extern const __wlang_argv: **char;

import std.string;
import std.alloc;

public set args(): [][]char {
  var ptr: *[]char = std::alloc::alloc(__wlang_argc * sizeof []char);
  for (var i: ulong = 0; i < __wlang_argc; i++) {
    ptr[i].ptr = __wlang_argv[i];
    ptr[i].len = std::string::strlen(__wlang_argv[i]);
  }

  var res: [][]char;
  res.ptr = ptr;
  res.len = __wlang_argc;
  return res;
}
