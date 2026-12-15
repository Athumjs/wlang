import std.io;
import std.string;
using std.io;
using std.string;

set main() {
  var str: StringBuilder = StringBuilder.new();
  str.append("Hello ");
  str.append("World ");
  str.append_int(2026);
  str.append_char('!');
  var text = str.as_slice();
  printl(text);
  printl($"length: {text.len}");
  str.free();
  return 0;
}
