extern set malloc(size: ulong): *auto;

var x: *int = 0 as *int;

set main() {
  if (x == (0 as *int))
    return 1;

  return 0;
}
