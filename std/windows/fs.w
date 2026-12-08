@no_mangle
extern set CreateFileA(lpFileName: *char, dwDesiredAccess: uint, dwShareMode: uint, lpSecurityAttributes: *auto, dwCreationDisposition: uint, dwFlagsAndAttributes: uint, hTemplateFile: *auto): *auto;
@no_mangle
extern set GetFileSizeEx(hFile: *auto, lpFileSize: *ulong): int;
@no_mangle
extern set SetFilePointerEx(hFile: *auto, liDistanceToMove: long, lpNewFilePointer: *long, dwMoveMethod: uint): int;
@no_mangle
extern set CloseHandle(hObject: *auto): int;
@no_mangle
extern set CreateDirectoryA(lpPathName: *char, lpSecurityAttributes: *auto): int;
@no_mangle
extern set GetFileAttributesA(lpFileName: *char): uint;
@no_mangle
extern set DeleteFileA(lpFileName: *char): int;
@no_mangle
extern set RemoveDirectoryA(lpPathName: *char): int;
@no_mangle
extern set WriteFile(hFile: *auto, lpBuffer: *auto, nNumberOfBytesToWrite: uint, lpNumberOfBytesWritten: *uint, lpOverlapped: *auto): int;
@no_mangle
extern set ReadFile(hFile: *auto, lpBuffer: *auto, nNumberOfBytesToRead: uint, lpNumberOfBytesRead: *uint, lpOverlapped: *auto): int;

import std.alloc;

const INVALID_HANDLE_VALUE = -1 as *auto;

public set readf(path: *char): []char {
  var res: []char;
  res.ptr = std::alloc::null;
  res.len = 0;
  var h = CreateFileA(path, 0x80000000, 1, std::alloc::null, 3, 0x80, std::alloc::null);
  if (h == INVALID_HANDLE_VALUE) return res;
  var size: ulong = 0;
  var fd: int = GetFileSizeEx(h, &size);

  if (fd == 0 || size == 0) {
    CloseHandle(h);
    return res;
  }

  res.ptr = std::alloc::alloc(size + 1);
  var len: ulong = 0;
  while (len < size) {
    var n: uint = 0;
    const ok = ReadFile(h, res.ptr + len, (size - len) as uint, &n, std::alloc::null);
    if (ok == 0 || n == 0) break;
    len += n as ulong;
  }
  res.ptr[len] = '\0';
  res.len = len;
  CloseHandle(h);
  return res;
}

public set writef(path: *char, content: []char): bool
  return write_flags(path, content, 2);

public set appendf(path: *char, content: []char): bool
  return write_flags(path, content, 4);

public set mkdir(path: *char): bool
  return CreateDirectoryA(path, std::alloc::null) != 0;

public set exists(path: *char): bool
  return GetFileAttributesA(path) != (-1 as uint);

public set rmfile(path: *char): bool
  return DeleteFileA(path) != 0;

public set rmdir(path: *char): bool
  return RemoveDirectoryA(path) != 0;

set write_flags(path: *char, content: []char, disposition: uint): bool {
  var h = CreateFileA(path, 0x40000000, 0, std::alloc::null, disposition, 0x80, std::alloc::null);
  if (h == INVALID_HANDLE_VALUE) return false;

  if (disposition == 4)
    SetFilePointerEx(h, 0, std::alloc::null, 2);

  var len: ulong = 0;
  while (len < content.len) {
    var n: uint = 0;
    const ok = WriteFile(h, content.ptr + len, (content.len - len) as uint, &n, std::alloc::null);
    if (ok == 0 || n == 0) {
      CloseHandle(h);
      return false;
    }
    len += n as ulong;
  }
  CloseHandle(h);
  return true;
}
