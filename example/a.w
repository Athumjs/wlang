extern set malloc(size: ulong): *auto;

var x: *int = 0 as *int;

set main() {
  x = malloc(sizeof int);
  *x = 10;
  return *x;
}
