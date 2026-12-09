#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::attrib {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004528F0. Two hops with a refusal at each: the object, then the pointer it
// keeps at +0x14, then the first word of that. Either hop missing answers
// nothing. The eight bytes the original opens on the stack hold one write it
// never reads back.
void* FirstOfHeld(void* self) {
    if (self == nullptr) {
        return nullptr;
    }
    void* const held = At<void*>(self, 0x14);
    if (held == nullptr) {
        return nullptr;
    }
    return At<void*>(held, 0x0);
}

NFS_BIND_CODE(0x004528f0, nfs::attrib::FirstOfHeld);
NFS_DIAGNOSTIC_CODE(0x004528f0, nfs::attrib::FirstOfHeld);

}  // namespace nfs::attrib
