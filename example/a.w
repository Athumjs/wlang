import std.string;
import std.io;
using std.string;
using std.io;

set main() {
  var x: StringBuilder = StringBuilder.new();
  x.append_char('A');
  x.append_char('R');
  x.append_char('R');
  x.append_char('O');
  x.append_char('Z');
  x.append("\nFEIJÃO\n");
  x.append_int(10);
  x.append_char('\n');
  x.append_float(5.8, 2);
  x.append_char('\n');
  x.append_bool(true);
  x.append_char('\n');
  print(x.as_slice());
  return 0;
}
