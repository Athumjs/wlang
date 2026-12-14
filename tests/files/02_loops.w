import std.io;
using std.io;

set main() {
  var index = 0;
  printl("while:");

  while (true) {
    index++;
    if (index == 5) continue;
    printl($"Interaction: {index}");
    if (index >= 100) break;
  }

  printl("for:");

  for (var i = 0; i < 100; i++) {
    if (i >= 80) return 0;
    printl($"Interaction: {i}");
  }

  return 0;
}
