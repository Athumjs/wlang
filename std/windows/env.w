@no_mangle
extern set GetCommandLineA(): *char;

import std.alloc;

public set args(): [][]char {
  var cmd: *char = GetCommandLineA();
  var count: ulong = 0;
  var index: ulong = 0;

  while (cmd[index] != '\0') {
    while (cmd[index] == ' ' || cmd[index] == '\t') index++;
    if (cmd[index] == '"') {
      count++;
      index++;
      while(cmd[index] != '\0' && cmd[index] != '"') index++;
      if (cmd[index] == '"') index++;
    } else if (cmd[index] != '\0') {
      count++;
      index++;
      while(cmd[index] != '\0' && cmd[index] != ' ' && cmd[index] != '\t') index++;
    }
  }

  var ptr: *[]char = std::alloc::alloc(count * sizeof []char);

  index = 0;
  count = 0;
  while (cmd[index] != '\0') {
    while (cmd[index] == ' ' || cmd[index] == '\t') index++;
    if (cmd[index] == '"') {
      index++;
      var start: ulong = index;
      while(cmd[index] != '\0' && cmd[index] != '"') index++;
      ptr[count].ptr = &cmd[start];
      ptr[count++].len = index - start;
      if (cmd[index] == '"') index++;
    } else if (cmd[index] != '\0') {
      var start: ulong = index;
      while(cmd[index] != '\0' && cmd[index] != ' ' && cmd[index] != '\t') index++;
      ptr[count].ptr = &cmd[start];
      ptr[count++].len = index - start;
    }
  }

  var res: [][]char;
  res.ptr = ptr;
  res.len = count;
  return res;
}
