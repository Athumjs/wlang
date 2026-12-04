import std.mem;
import std.alloc;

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

public struct StringBuilder {
  private buffer: *char;
  private length: ulong;
  private capacity: ulong;

  set new(): StringBuilder {
    this.buffer = std::alloc::alloc(32);
    this.capacity = 32;
    this.length = 0;
    this.buffer[0] = '\0';
    return this;
  }

  set append_char(ch: char): void {
    this.grow(1);
    this.buffer[this.length] = ch;
    this.length++;
    this.buffer[this.length] = '\0';
  }

  set append_int(value: long): void {
    if (value == 0) {
      this.append_char('0');
      return;
    }

    var neg = false;
    var num: ulong = 0ULL;

    if (value < 0) {
      neg = true;
      num = (0 - value) as ulong;
    }

    if (value > 0)
      num = value as ulong;

    var tmp: char[24];
    var i = 23;
    tmp[23] = '\0';
    while (num > 0) {
      tmp[--i] = (num % 10) as char + '0';
      num /= 10;
    }

    if (neg)
      tmp[--i] = '-';

    this.append(&tmp[i]);
  }

  set append_uint(value: ulong): void {
    if (value == 0) {
      this.append_char('0');
      return;
    }

    var num: ulong = 0ULL;

    if (value > 0)
      num = value;

    var tmp: char[24];
    var i = 23;
    tmp[23] = '\0';
    while (num > 0) {
      tmp[--i] = (num % 10) as char + '0';
      num /= 10;
    }

    this.append(&tmp[i]);
  }

  set append_float(value: double, precision: int): void {
    if (value != value) {
      this.append("nan");
      return;
    }

    if (value < 0.0) {
      this.append_char('-');
      value = -value;
    }

    if (value > 1.7976931348623157e308) {
      this.append("inf");
      return;
    }
    
    var rounding = 0.5;
    for (var i = 0; i < precision; i++)
      rounding /= 10.0;
    value += rounding;
    var int_part = value as ulong;
    this.append_uint(int_part);
    this.append_char('.');
    var frac = value - (int_part as double);

    for (var i = 0; i < precision; i++) {
      frac *= 10.0;
      var digit = frac as int;
      this.append_char((digit as char) + '0');
      frac -= (digit as double);
    }
  }

  set append_bool(value: bool): void {
    if (value == true) this.append("true");
    else this.append("false");
  }

  set append_schar(value: []char): void {
    this.grow(value.len);
    std::mem::memcpy(this.buffer + this.length, value.ptr, value.len);
    this.length += value.len;
    this.buffer[this.length] = '\0';
  }

  set append(str: *char): void {
    var size = strlen(str);
    this.grow(size);
    std::mem::memcpy(this.buffer + this.length, str, size);
    this.length += size;
    this.buffer[this.length] = '\0';
  }

  set as_slice(): []char {
    var slice: []char;
    slice.ptr = this.buffer;
    slice.len = this.length;
    return slice;
  }

  set free(): void {
    std::alloc::free(this.buffer);
    this.buffer = std::alloc::null;
    this.length = 0;
    this.capacity = 0;
  }

  private set grow(len: ulong): void {
    if (this.length + len + 1 <= this.capacity) return;
    var new_cap = this.capacity;
    while (new_cap < this.length + len + 1) new_cap *= 2;
    this.buffer = std::alloc::realloc(this.buffer, new_cap);
    this.capacity = new_cap;
  }
};
