import std.io;
import std.fs;
using std.io;
using std.fs;

set main() {
  writefile("a.txt", "Hello World!");
  printl(readfile("a.txt"));
  appendfile("a.txt", "\nSecond Line\n");
  print(readfile("a.txt"));
  return 0;
}
