import std.io;
import std.mem;
import std.string;
using std.io;
using std.mem;
using std.string;

set main() {
  var buf: char[26];
  strcpy(&buf, "athum_user");
  print(buf);
  print("\n");
  strcat(&buf, ":athum_password");
  print(buf);
  print("\n");
  var delim = strchr(&buf, ':' as int) as *ubyte;
  const null = 0 as *ubyte;

  if (delim != null) {
    var user_len = (delim - (&buf as *ubyte)) as ulong;
    var user: char[26];
    memset(&user, 0, 26);
    memcpy(&user, &buf, user_len);
    user[user_len] = '\0';
    print("Your user is \"");
    print(user);
    print("\"\n");
  }

  return 0;
}

