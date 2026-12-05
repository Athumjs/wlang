import std.io;
using std.io;

struct Person {
    name: []char;
    age: int;
}

set main() {
    var person: Person = {
        name: "Carlos",
        age: 39
    };
    printl($"Hello, {person.name}!\nYou are {person.age} years old");
    return 0;
}
