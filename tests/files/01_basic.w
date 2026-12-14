import std.io;
using std.io;

set main() {
  var num1 = 10;
  var num2 = 10.5;
  var res = (num1 + (num2 as typeof num1)) as long;
  printl($"{num1} + {num2} = {res}");
  var num3 = 2;
  var resf = (num1 as float) + (num3 as float);
  printl($"{num1} + {num3} = {resf:.2}");
  return 0;
}
