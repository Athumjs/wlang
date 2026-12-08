@no_mangle
extern set syscall_(num: long, ...);

import std.string;

public set print(str: []char): void
  syscall_(1, 1, str.ptr, str.len);

public set printl(str: []char): void {
  print(str);
  print("\n");
}

public set read(buf: []char): long
  return syscall_(0, 0, buf.ptr, buf.len);

public set readline(): []char {
  var str: std::string::StringBuilder = std::string::StringBuilder.new();
  while (true) {
    var ch: char;
    syscall_(0, 0, &ch, 1);
    if (ch == '\n') break;
    if (ch == '\r') continue;
    str.append_char(ch);
  }
  return str.as_slice();
}
