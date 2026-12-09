#pragma once
#include <cstddef>
namespace nfs::audio {
using NativeSignalPull = int (*)(void*, int, const float*, float*, unsigned);
using NativeSignalRelease = void* (*)(void*);
struct NativeSignalServices {
    void* (*allocate)(unsigned);
    void* (*release)(void*);
};
// These services only own storage. All signal calculations remain native C++.
void SetNativeSignalServices(NativeSignalServices services);
int PullNativeSignal(void* source, int count, const float* first, float* second, unsigned flag);
}
