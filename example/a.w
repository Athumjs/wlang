struct Test {
  set sum(x: int, y: int)
    return x + y;
};

set main() {
  var x: Test;
  return x.sum(10, 10);
}
