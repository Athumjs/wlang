@no_mangle
extern set GetStdHandle(nStdHandle: int): *auto;
@no_mangle
extern set WriteFile(hFile: *auto, lpBuffer: *auto, nNumberOfBytesToWrite: uint, lpNumberOfBytesWritten: *uint, lpOverlapped: *auto): int;
@no_mangle
extern set ReadFile(hFile: *auto, lpBuffer: *auto, nNumberOfBytesToRead: uint, lpNumberOfBytesRead: *uint, lpOverlapped: *auto): int;

import std.string;
import std.alloc;

public set print(str: []char): void {
  var out = GetStdHandle(-11);
  var written: uint = 0;
  WriteFile(out, str.ptr, str.len as uint, &written, std::alloc::null);
}

public set printl(str: []char): void {
  print(str);
  print("\n");
}

public set read(buf: []char): long {
  var in = GetStdHandle(-10);
  var bytes: uint = 0;
  ReadFile(in, buf.ptr, buf.len as uint, &bytes, std::alloc::null);
  return bytes as long;
}

public set readline(): []char {
  var str: std::string::StringBuilder = std::string::StringBuilder.new();
  var in = GetStdHandle(-10);
  while (true) {
    var ch: char;
    var bytes: uint =  0;
    ReadFile(in, &ch, 1, &bytes, std::alloc::null);
    if (bytes == 0) break;
    if (ch == '\n') break;
    if (ch == '\r') continue;
    str.append_char(ch);
  }
  return str.as_slice();
}
