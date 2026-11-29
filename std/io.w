extern set syscall_(num: int, ...);

public set print(str: []char): void
  syscall_(1, 1, str.ptr, str.len, 0, 0, 0);
