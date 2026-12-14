import std.io;
using std.io;

set main() {
  var x = 10;
  var y = &x;
  printl($"x: {x}");
  *y = 20;
  printl($"x: {x} | y: {*y}");
  var z = &y;
  **z = 30;
  printl($"x: {x} | y: {*y} | z: {**z}");
  return 0;
}
