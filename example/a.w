import std.io;
import std.mem;
using std.io;
using std.mem;

set main() {
  var buf: char[25];
  memcpy(&buf, "athum_user:athum_password", 25);
  var delim = memchr(&buf, ':' as int, 25) as *ubyte;
  const null = 0 as *ubyte;

  if (delim != null) {
    var user_len = (delim - (&buf as *ubyte)) as ulong;
    var user: char[25];
    memcpy(&user, &buf, user_len);
    print("Your user is \"");
    print(user);
    print("\"\n");
  }

  return 0;
}

