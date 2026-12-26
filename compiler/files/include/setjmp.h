#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef int jmp_buf[48];
int _setjmp(jmp_buf) __attribute__((returns_twice));
void _longjmp(jmp_buf, int) __attribute__((noreturn));
#ifdef __cplusplus
}
#endif
