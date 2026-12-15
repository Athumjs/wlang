import std.io;
using std.io;

set main() {
  decrement(10);
  printl($"result: {add(10, 20, 30, 40, 50, 60, 70, 80, 90)}");
  return 0;
}

set decrement(value: int) {
  if (value == 0) return;
  printl($"value: {value}");
  decrement(value - 1);
}

set add(a: int, b: int, c: int, d: int, e: int, f: int, g: int, h: int, i: int) {
  var result = a;
  result += b;
  result -= c;
  result *= d;
  result /= e;
  result %= f;
  result = result + ((-g * h) / i);
  return result;
}
