/* The Cell SDK system call macros src/native.c uses, on PSL1GHT's. */
#ifndef DS345_COMPAT_SYSCALL_H
#define DS345_COMPAT_SYSCALL_H
#include <ppu-lv2.h>
#define system_call_1(n, a)          lv2syscall1(n, a)
#define system_call_2(n, a, b)       lv2syscall2(n, a, b)
#define system_call_4(n, a, b, c, d) lv2syscall4(n, a, b, c, d)
#endif
