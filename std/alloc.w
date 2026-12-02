extern set syscall_(num: long, ...): *auto;

struct Header {
  size: ulong;
  is_free: bool;
  next: *Header;
  padding: ulong;
};

var head: *Header = 0 as *Header;
public const null = 0 as *auto;

set split(head: *Header, size: ulong): void {
  if (head.size >= size + sizeof Header + 16) {
    var address = (head as *ubyte) + sizeof Header + size;
    var rest = address as *Header;
    rest.size = head.size - size - sizeof Header;
    rest.is_free = true;
    rest.next = head.next;
    head.size = size;
    head.next = rest;
  }
}

public set alloc(size: ulong): *auto {
  if (size == 0) return null;
  size = (size + 15) & ~15;
  var h = head;
  while (h != null) {
    if (h.is_free) {
      if (h.size >= size) { 
        split(h, size);
        h.is_free = false;
        return (h as *ubyte) + sizeof Header;
      }
    } 

    h = h.next;
  }
  var total = size + sizeof Header;
  if (total < 65536) total = 65536;
  else total = (total + 65535) & ~65535;
  var ptr = syscall_(9, null, total, 3, 34, -1, 0);
  if (ptr as long < 0) return null;
  var new = ptr as *Header;
  new.size = total - sizeof Header;
  new.next = head;
  head = new;
  split(new, size);
  new.is_free = false;
  return (new as *ubyte) + sizeof Header;
}

public set free(ptr: *auto): void {
  if (ptr == null) return;
  var h = ((ptr as *ubyte) - sizeof Header) as *Header;
  h.is_free = true;
  var curr = head;
  while (curr != null && curr.next != null) {
    var is_ajdacent = (curr as *ubyte) + sizeof Header + curr.size == (curr.next as *ubyte);
    if (curr.is_free && curr.next.is_free && is_ajdacent) {
      curr.size += sizeof Header + curr.next.size;
      curr.next = curr.next.next;
    } else curr = curr.next;
  }
}
