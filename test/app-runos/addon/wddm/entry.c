#include <windows.h>
int _fltused = 0x9875;
void WINAPI run(void);
void __cdecl __security_init_cookie(void);

void WINAPI entry(void)
{
    __security_init_cookie();
    run();
}
