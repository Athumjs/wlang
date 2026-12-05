import std.io;
using std.io;

struct Person {
    name: []char;
    age: int;
}

set main() {
  var x = true;
  var person: Person = x ? {
    name: "Kaio",
    age: 19
  } : {
    name: "Carlos",
    age: 39
  };
  printl($"Hello, {person.name}!\nYou are {person.age} years old");
  return 0;
}
