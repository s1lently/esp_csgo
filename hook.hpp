#pragma once
#include <windows.h>
#include <cstdint>

// Minimal VMT Hook
class vmt_hook {
    uintptr_t* table;
    uintptr_t* original;
    uintptr_t* clone;
    size_t count = 0;
public:
    vmt_hook(void* instance) {
        table = *reinterpret_cast<uintptr_t**>(instance);
        while (reinterpret_cast<uintptr_t*>(table)[count]) count++;
        original = table;
        clone = new uintptr_t[count];
        memcpy(clone, table, sizeof(uintptr_t) * count);
        *reinterpret_cast<uintptr_t**>(instance) = clone;
    }
    ~vmt_hook() {
        if (table && original) *reinterpret_cast<uintptr_t**>(table) = original;
        delete[] clone;
    }
    template<typename T> T get_original(int index) { return reinterpret_cast<T>(original[index]); }
    void hook(int index, void* func) { clone[index] = (uintptr_t)func; }
    void unhook(int index) { clone[index] = original[index]; }
};

// Minimal x64 Detour (No LDE, assumes adequate length)
class x64_detour {
    void* target = nullptr;
    void* trampoline = nullptr;
    unsigned char original_bytes[14];
    bool hooked = false;
public:
    ~x64_detour() { unhook(); if (trampoline) VirtualFree(trampoline, 0, MEM_RELEASE); }
    template <typename T> T get_original() { return reinterpret_cast<T>(trampoline); }

    bool hook(void* src, void* dst) {
        if (hooked) return false;
        target = src;
        trampoline = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!trampoline) return false;

        DWORD old;
        VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old);
        memcpy(original_bytes, target, 14);
        
        memcpy(trampoline, original_bytes, 14);
        uint8_t jmp[] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };
        memcpy((uint8_t*)trampoline + 14, jmp, 6);
        *(uintptr_t*)((uint8_t*)trampoline + 20) = (uintptr_t)target + 14;

        memcpy(target, jmp, 6);
        *(uintptr_t*)((uint8_t*)target + 6) = (uintptr_t)dst;
        
        VirtualProtect(target, 14, old, &old);
        return hooked = true;
    }

    void unhook() {
        if (!hooked) return;
        DWORD old;
        VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old);
        memcpy(target, original_bytes, 14);
        VirtualProtect(target, 14, old, &old);
        hooked = false;
    }
};
