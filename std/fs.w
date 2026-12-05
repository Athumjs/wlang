extern set syscall_(num: long, ...);

import std.alloc;

public set readfile(path: *char): []char {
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
  while (len < size)
    len += syscall_(0, fd, res.ptr, size);
  res.ptr[len] = '\0';
  res.len = len;
  syscall_(3, fd);
  return res;
}

public set writefile(path: *char, content: []char): bool {
  var fd: long = syscall_(2, path, 577, 420);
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

public set appendfile(path: *char, content: []char): bool {
  var fd: long = syscall_(2, path, 1089, 420);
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
