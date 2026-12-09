#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

namespace nfs::frontend {

// 0x005DDB00 -- the element at index of the object's own array, guarded by the
// count that sits in front of it. The comparison is unsigned, so a negative
// index handed in as an int falls out of the array the same way a large one
// does.
void* NFS_THISCALL ElementWithinCount_5ddb00(void* self, unsigned index) {
    if (index >= At<unsigned>(self, 0xb4u)) {
        return nullptr;
    }
    return At<void*>(self, 0xb8u + index * 4u);
}

// 0x004061B0 -- one of two slots, and the body it points at rather than the
// slot. Here the bound is signed and it is two: the object holds a pair.
void* NFS_THISCALL cFrontendDatabase_GetPlayerCarStable(void* self, int index) {
    if (index < 0 || index >= 2) {
        return nullptr;
    }
    // The original adds 0x414 to whatever the slot holds and does not test
    // it, so an empty slot answers 0x414 rather than zero. Kept, and written
    // as arithmetic on the number rather than on the pointer: adding to a null
    // pointer is undefined in C++ and defined in the bytes we are copying.
    const unsigned slot =
        At<unsigned>(self, 0x10u + static_cast<unsigned>(index) * 4u);
    return reinterpret_cast<void*>(slot + 0x414u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ddb00, nfs::frontend::ElementWithinCount_5ddb00);
NFS_DIAGNOSTIC_CODE(0x005ddb00, nfs::frontend::ElementWithinCount_5ddb00);
NFS_BIND_CODE(0x004061b0, nfs::frontend::cFrontendDatabase_GetPlayerCarStable);
NFS_DIAGNOSTIC_CODE(0x004061b0, nfs::frontend::cFrontendDatabase_GetPlayerCarStable);
