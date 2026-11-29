extern set syscall_(a1: auto, a2: auto, a3: auto, a4: auto, a5: auto, a6: auto, a7: auto);

public struct Test {
  num: int;
};

public set print(str: []char): void
  syscall_(1, 1, str.ptr, str.len, 0, 0, 0);
