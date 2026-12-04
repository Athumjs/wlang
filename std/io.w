extern set syscall_(num: long, ...);

public set print(str: []char): void
  syscall_(1, 1, str.ptr, str.len, 0, 0, 0);

public set printl(str: []char): void {
  print(str);
  print("\n");
}
