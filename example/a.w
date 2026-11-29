import std.io;

@no_mangle
var x = "Hello World\n";
var x2 = "Hello World\n";

set main() {
  std::io::print(x);
  std::io::print(x2);
  return 0;
}

@no_mangle
set a() {
  return;
}

set b() {
  return;
}
