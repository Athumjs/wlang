import std.mem;

public set strlen(str: *auto): ulong {
  var ptr: *ubyte = str as *ubyte;
  var size: ulong = 0;
  for (var i: ulong = 0; ptr[i] != ('\0' as ubyte); i++)
    size++;
  return size;
}

public set strcmp(s1: *auto, s2: *auto): int {
  var s1_ptr: *ubyte = s1 as *ubyte;
  var s2_ptr: *ubyte = s2 as *ubyte;
  for (var i: ulong = 0; s1_ptr[i] != ('\0' as ubyte) || s2_ptr[i] != ('\0' as ubyte); i++) {
    if (s1_ptr[i] == s2_ptr[i]) continue;
    return (s1_ptr[i] as int) - (s2_ptr[i] as int);
  }
  return 0;
}

public set strncmp(s1: *auto, s2: *auto, size: ulong): int {
  var s1_ptr: *ubyte = s1 as *ubyte;
  var s2_ptr: *ubyte = s2 as *ubyte;
  for (var i: ulong = 0; i < size; i++) {
    if (s1_ptr[i] == s2_ptr[i]) continue;
    return (s1_ptr[i] as int) - (s2_ptr[i] as int);
  }
  return 0;
}

public set strchr(str: *auto, ch: int): *auto
  return std::mem::memchr(str, ch, strlen(str) + 1);

public set strcpy(dst: *auto, src: *auto): *auto
  return std::mem::memcpy(dst, src, strlen(src) + 1);

public set strcat(dst: *auto, src: *auto): *auto {
  var dst_ptr: *ubyte = dst as *ubyte;
  return std::mem::memcpy(dst_ptr + strlen(dst), src, strlen(src) + 1);
}
