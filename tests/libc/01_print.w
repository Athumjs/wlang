@no_mangle
extern set printf(format: *char, ...);

set main() {
  printf("Welcome to Wlang Spec %d Version!\n", 26);
  return 0;
}
