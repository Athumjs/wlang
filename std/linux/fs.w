@no_mangle
extern set syscall_(num: long, ...);

import std.alloc;

public set readf(path: *char): []char {
  var res: []char;
  res.ptr = std::alloc::null;
  res.len = 0;
  var fd: long = syscall_(2, path, 0, 0);
  if (fd < 0) return res;
  var size: ulong = syscall_(8, fd, 0, 2);
  syscall_(8, fd, 0, 0);
  if (size <= 0) {
    syscall_(3, fd);
    return res;
  }
  res.ptr = std::alloc::alloc(size + 1);
  var len: ulong = 0;
  while (len < size) {
    var n: long = syscall_(0, fd, res.ptr + len, size - len);
    if (n <= 0) break;
    len += n as ulong;
  }
  res.ptr[len] = '\0';
  res.len = len;
  syscall_(3, fd);
  return res;
}

public set writef(path: *char, content: []char): bool
  return write_flags(path, content, 577);

public set appendf(path: *char, content: []char): bool
  return write_flags(path, content, 1089);

public set mkdir(path: *char): bool
  return syscall_(83, path, 493) == 0;

public set exists(path: *char): bool
  return syscall_(21, path, 0) == 0;

public set rmfile(path: *char): bool
  return syscall_(87, path) == 0;

public set rmdir(path: *char): bool
  return syscall_(84, path) == 0;

set write_flags(path: *char, content: []char, flags: long): bool {
  var fd: long = syscall_(2, path, flags, 420);
  if (fd < 0) return false;
  var len: ulong = 0;
  while (len < content.len) {
    var n: long = syscall_(1, fd, content.ptr + len, content.len - len);
    if (n <= 0) {
      syscall_(3, fd);
      return false;
    }
    len += n as ulong;
  }
  syscall_(3, fd);
  return true;
}
