// runtime wlang
.section .bss
.globl __wlang_argc
.globl __wlang_argv

__wlang_argc: .quad 0
__wlang_argv: .quad 0

.section .text
.globl _start
.globl syscall_

_start:
  mov (%rsp), %rax
  mov %rax, __wlang_argc(%rip)
  leaq 8(%rsp), %rax
  mov %rax, __wlang_argv(%rip)
  call main
  movl %eax, %edi
  movl $60, %eax
  syscall

syscall_:
  movq %rdi, %rax
  movq %rsi, %rdi
  movq %rdx, %rsi
  movq %rcx, %rdx
  movq %r8, %r10
  movq %r9, %r8
  movq 8(%rsp), %r9
  syscall
  ret
