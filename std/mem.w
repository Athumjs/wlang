public set memset(dst: *auto, value: int, size: ulong): *auto {
  var ptr: *ubyte = dst as *ubyte;
  for (var i: ulong = 0; i < size; i++)
    ptr[i] = value as ubyte;
  return dst;
}

public set memcpy(dst: *auto, src: *auto, size: ulong): *auto {
  var dst_ptr: *ubyte = dst as *ubyte;
  var src_ptr: *ubyte = src as *ubyte;
  for (var i: ulong = 0; i < size; i++)
    dst_ptr[i] = src_ptr[i];
  return dst;
}

public set memmove(dst: *auto, src: *auto, size: ulong): *auto {
  var dst_ptr: *ubyte = dst as *ubyte;
  var src_ptr: *ubyte = src as *ubyte;
  if (dst_ptr <= src_ptr) {
    for (var i: ulong = 0; i < size; i++)
      dst_ptr[i] = src_ptr[i];
  } else {
    for (var i: ulong = size; i > 0; i--)
      dst_ptr[i - 1] = src_ptr[i - 1];
  }
  return dst;
}
