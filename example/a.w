import std.alloc;
using std.alloc;

set main() {
  var x = alloc(sizeof int) as *int;
  *x = 10;
  var y = *x;
  free(x);
  return y;
}

