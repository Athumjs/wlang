import std.io;
using std.io;

set main() {
  var x: []int = [10, 20, 30, 40, 50];
  var y = [5, 10, 15, 20];

  for (var i: ulong = 0; i < x.len; i++)
    printl($"item {i}: {x[i]}");

  for (var i = 0; i < 4; i++)
    printl($"item {i}: {y[i]}");

  return 0;
}
