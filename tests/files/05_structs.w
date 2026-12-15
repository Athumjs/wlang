import std.io;
using std.io;

struct Person {
  name: []char;
  age: int;

  set show(): void {
    var status = this.age >= 18 ? "adult" : "minor";
    printl($"Hello, {this.name}! You are an {status}.");
  }
}

set main() {
  var person: Person = {
    name: "John",
    age: 39
  };

  person.show();
  return 0;
}
