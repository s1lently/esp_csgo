#include "docheat.hpp"
#include <process.h>

int __stdcall DllMain(void* h, unsigned long r, void*) {
    if (r == 1) {
        AllocConsole();
        _beginthreadex(0, 0, initialize_dx11, 0, 0, 0);
    }
    return 1;
}