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

// The argument goes to one function always and to a second only while a field
// holds something; the second time a byte is cleared afterwards.
template <unsigned First, unsigned Field, unsigned Second, unsigned Flag>
void NFS_THISCALL NotifyThenClear(void* self, void* a) {
    CodeAt<void NFS_THISCALL(void*, void*)>(First)(self, a);
    if (At<void*>(self, Field) == nullptr) {
        return;
    }
    CodeAt<void NFS_THISCALL(void*, void*)>(Second)(self, a);
    At<unsigned char>(self, Flag) = 0u;
}

// The argument is asked what it is, through its own table, and remembered in a
// field only if the answer is of one particular kind. The kind is a dozen bits
// four places up in the first word of whatever the answer points at.
template <unsigned Slot, unsigned Mask, unsigned Kind, unsigned Field>
void NFS_THISCALL RememberIfKind(void* self, void* a) {
    void** vtable = *reinterpret_cast<void***>(a);
    void* answer =
        reinterpret_cast<void* (NFS_THISCALL *)(void*)>(vtable[Slot / 4])(a);
    unsigned word = *reinterpret_cast<unsigned*>(answer);
    if (((word >> 4) & Mask) == Kind) {
        At<void*>(self, Field) = a;
    }
}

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

NFS_BIND_CODE(0x004a6750, nfs::shape11::SplitAndForward<0x49d800u>);
NFS_DIAGNOSTIC_CODE(0x004a6750, nfs::shape11::SplitAndForward<0x49d800u>);
NFS_BIND_CODE(0x004c3e00, nfs::shape11::NotifyThenClear<0x4c3980u, 0x34u, 0x4e52a0u, 0x124u>);
NFS_DIAGNOSTIC_CODE(0x004c3e00, nfs::shape11::NotifyThenClear<0x4c3980u, 0x34u, 0x4e52a0u, 0x124u>);
NFS_BIND_CODE(0x004c3e30, nfs::shape11::NotifyThenClear<0x4c3980u, 0x34u, 0x4e52a0u, 0x124u>);
NFS_DIAGNOSTIC_CODE(0x004c3e30, nfs::shape11::NotifyThenClear<0x4c3980u, 0x34u, 0x4e52a0u, 0x124u>);
NFS_BIND_CODE(0x004e0a90, nfs::shape11::RememberIfKind<0x4u, 0xfffu, 0x2u, 0x540u>);
NFS_DIAGNOSTIC_CODE(0x004e0a90, nfs::shape11::RememberIfKind<0x4u, 0xfffu, 0x2u, 0x540u>);

}  // namespace
