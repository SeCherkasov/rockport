#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::sim {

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

// 0x006E9CC0. The held pointer at +0x0C let go when it names the same thing as
// the argument -- both absent, or both present with the same word at +0x04.
void NFS_THISCALL ReleaseIfSame_6e9cc0(void* self, const void* other) {
    const void* const held = At<const void*>(self, 0xc);
    if (held == nullptr) {
        if (other == nullptr) {
            At<const void*>(self, 0xc) = nullptr;
        }
        return;
    }
    if (other == nullptr) {
        return;
    }
    if (At<unsigned>(held, 0x4) == At<unsigned>(other, 0x4)) {
        At<const void*>(self, 0xc) = nullptr;
    }
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006e9cc0, nfs::sim::ReleaseIfSame_6e9cc0);
NFS_DIAGNOSTIC_CODE(0x006e9cc0, nfs::sim::ReleaseIfSame_6e9cc0);
