extern set printf(format: char*, c1: int);
extern set malloc(size: ulong): auto;

struct Test {
  num: int;
};

set main() {
  var x: Test* = malloc(2 * sizeof Test);
  x[0].num = 10;
  x[1].num = 20;
  printf("%d\n", x[0].num);
  return 0;
}
