import std.io;
import std.fs;
using std.io;
using std.fs;

set main() {
  if (exists("a.txt"))
    printl("existe");
  else printl("n existe");
  remove("a.txt");
  return 0;
}
