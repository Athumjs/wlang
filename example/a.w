import std.io;
import std.mem;
using std.io;
using std.mem;

set main() {
  var buf: char[6];
  memcpy(&buf, "ABCDE", 6);
  var ptr = (&buf as *ubyte) + 2;
  memmove(&buf, ptr, 2);
  print(buf);
  return 0;
}
