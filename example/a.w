import std.io;
import std.mem;
using std.io;
using std.mem;

set main() {
  var x: char[17];
  memset(&x, 65, 16);
  x[16] = '\0';
  print(x);
  print("\n");
  var y: char[14];
  memcpy(&y, "Hello World!\n", 14);
  print(y);
  return 0;
}
