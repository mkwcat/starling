#include "Apploader.hpp"
#include "Heap.hpp"
#include "System.hpp"
#include "cassert"
#include <CPUCache.hpp>
#include <Console.hpp>
#include <IPC.h>
#include <Import.h>
#include <ImportInfo.hpp>
#include <Import_RVL_OS.h>
#include <LoMem.hpp>
#include <Log.hpp>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

REPLACE int main(
    [[maybe_unused]] int argc, [[maybe_unused]] char** argv
) {
    Heap::Init();

    // Enable log mutex as we can now allocate memory for it
    Log::g_useMutex = true;

    PRINT(System, INFO, "> Entering Channel");

    Channel::System::Init();
    Channel::System::Run();
    Channel::System::Shutdown();

    return 0;
}

extern "C" void __eabi() {}

REPLACE void std::exit(
    [[maybe_unused]] int status
) {
    Log::g_useMutex = false;

    PRINT(System, INFO, "> Exiting");

#if 0
    if (ReadU32(0x80001804) == 0x53545542 /* STUB */ &&
        ReadU32(0x80001808) == 0x48415858 /* HAXX */) {
        OSDisableInterrupts();

        PRINT(System, INFO, "> meow");

        for (int i = 0; i < 32; i++) {
            IOS_Close(i);
        }

        PRINT(System, INFO, "> closed");

        // Correct IOS version for the stub
        os1->ios_number = 58;
        DCache::Store(&os1->ios_number, sizeof(os1->ios_number));

        ((void (*)(void)) 0x80001800)();
        while (true) {
        }
    }
#endif

    PRINT(System, INFO, "> nya");

    OSReturnToMenu();

    // Shouldn't return but spin infinitely if it somehow does
    while (true) {
    }
}

typedef void (*PFN_voidfunc)();
__attribute__((section(".ctors"))) extern PFN_voidfunc _ctors_start[];
__attribute__((section(".ctors"))) extern PFN_voidfunc _ctors_end[];

extern "C" void __init_cpp();

extern "C" REPLACE void __init_user() {
    g_useRvlIpc = true;

    __init_cpp();

    for (PFN_voidfunc* ctor = _ctors_start; ctor != _ctors_end && *ctor; ++ctor) {
        (*ctor)();
    }
}

extern "C" void OSPanic(const char* file, int line, const char* format, ...);

void std::__::stored_assert::abort() const {
    OSPanic(file, line, "%s", expr);
    std::unreachable();
}

extern "C" REPLACE void ConfigBATs() {}

extern "C" REPLACE void someprintf(const char* str);

void VReport(
    const char* source, const char* format, std::va_list args
) {
    char str[80] = {};

    std::vsnprintf(str, sizeof(str), format, args);

    char* strPtr = str;
    while (*strPtr != '\0') {
        char* endPtr = std::strchr(strPtr, '\n');

        if (endPtr == nullptr) {
            endPtr = strPtr + std::strlen(strPtr);
        }

        u32  curLen = std::distance(strPtr, endPtr);

        char newStr[80] = {};
        std::strncpy(newStr, strPtr, curLen);

        Console::Print("I[");
        Console::Print(source);
        Console::Print("] ");
        Console::Print(newStr);
        Console::Print("\n");

        strPtr = endPtr;
        if (*strPtr == '\n') {
            strPtr++;
        }
    }
}

extern "C" REPLACE void RVL_vprintf(
    const char* format, std::va_list args
) {
    VReport("OSReport", format, args);
}

extern "C" REPLACE void WUD_DEBUGPrint(
    const char* format, ...
) {
    (void) format;

#if 0
    std::va_list args;
    va_start(args, format);
    VReport("WUD_DEBUGPrint", format, args);
    va_end(args);
#endif
}

extern "C" REPLACE s32 ESP_GetTitleId(
    [[maybe_unused]] u64* titleID
) {
    // Should fail on its own, but just to enforce it
    return -1017;
}

// Greatly improves init performance by disabling NWC24 code
extern "C" REPLACE void __OSInitNet() {}
