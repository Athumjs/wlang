import std.mem;

public set parse_int(str: []char): long {
  var res: long = 0;
  var neg: bool = false;
  var i: ulong = 0;

  while (i < str.len && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r'))
    i++;

  if (i < str.len && str[i] == '-') {
    neg = true;
    i++;
  }

  while (i < str.len) {
    var ch: char = str[i];
    if (ch < '0' || ch > '9') break;
    res = res * 10 + ((ch - '0') as long);
    i++;
  }

  if (neg) return -res;
  return res;
}

public set parse_uint(str: []char): ulong {
  var res: ulong = 0;
  var i: ulong = 0;

  while (i < str.len && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r'))
    i++;

  while (i < str.len) {
    var ch: char = str.ptr[i];
    if (ch < '0' || ch > '9') break;
    res = res * 10 + ((ch - '0') as ulong);
    i++;
  }

  return res;
}

public set parse_float(str: []char): double {
  var res: double = 0.0;
  var neg: bool = false;
  var i: ulong = 0;

  while (i < str.len && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r'))
    i++;

  if (i < str.len && str[i] == '-') {
    neg = true;
    i++;
  }

  while (i < str.len) {
    var ch: char = str[i];
    if (ch < '0' || ch > '9') break;
    res = res * 10.0 + (((ch - '0') as int) as double);
    i++;
  }
  
  if (i < str.len && str[i] == '.') {
    i++;
    var div = 10.0;
    while (i < str.len) {
      var ch: char = str[i];
      if (ch < '0' || ch > '9') break;
      res += (((ch - '0') as int) as double) / div;
      div *= 10.0;
      i++;
    }
  }

  if (neg) return -res;
  return res;
}

public set parse_bool(str: []char): bool {
  var i: ulong = 0;

  while (i < str.len && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n' || str[i] == '\r'))
    i++;

  if (str.len - i < 4) return false;
  return std::mem::memcmp(str.ptr + i, "true", 4) == 0;
}
