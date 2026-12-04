import std.io;
using std.io;

set main() {
  var name = readline();
  printl($"your name is {name}");
  var buf: char[64];
  var slice: []char;
  slice.ptr = buf;
  slice.len = 64;
  read(slice);
  print($"your type: {slice}");
  return 0;
}
