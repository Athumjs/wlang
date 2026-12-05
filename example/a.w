import std.io;
import std.fs;
using std.io;
using std.fs;

set main() {
  var x = mkdir("text");
  if (x)
    printl("success!");
  else printl("failed.");
  x = rmdir("test");
  if (x)
    printl("success!");
  else printl("failed.");
  return 0;
}
