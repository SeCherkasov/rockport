#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Two fields of the object are handed on as places to write into, wedged
// between the caller's four arguments, and the object itself is not the one
// that receives them: a third field is. The answer is a byte and it is always
// the same byte, which is why every caller of these two ignores it.
template <unsigned Target>
unsigned char NFS_THISCALL SplitAndForward(void* self, void* a, void* b,
                                           void* c, void* d) {
    CodeAt<void NFS_THISCALL(void*, void*, void*, void*, void*, void*,
                                 void*)>(Target)(
        At<void*>(self, 0xc), a, b,
        static_cast<unsigned char*>(self) + 0x10,
        static_cast<unsigned char*>(self) + 0x14, c, d);
    return 1;
}

}  // namespace nfs::shape11

namespace {

NFS_BIND_CODE(0x00494790, nfs::shape11::SplitAndForward<0x48f990u>);
NFS_DIAGNOSTIC_CODE(0x00494790, nfs::shape11::SplitAndForward<0x48f990u>);

}  // namespace
