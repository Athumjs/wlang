// windows runtime wlang
.section .text
.globl mainCRTStartup

mainCRTStartup:
  subq $40, %rsp
  call main
  movl %eax, %ecx
  call ExitProcess
