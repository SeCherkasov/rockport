#include "core/fill.h"
#include "core/hook.h"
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

// 0x00452C60. Whether the value we hold has drifted from the one the source
// holds. Nothing held and nothing pointed at both count as drifted; the bit
// 0x10 of the holder's flags says the question does not apply. See the header
// for the arm MSVC left unreachable.
bool NFS_THISCALL DiffersFromSource(void* self) {
    void* const holder = At<void*>(self, 0x8);
    if (holder == nullptr) return true;
    void* const value = At<void*>(self, 0x4);
    if (value == nullptr) return true;
    if ((At<unsigned char>(holder, 0xb) & 0x10) != 0) return false;
    const void* const source = At<void*>(self, 0x0);
    return value != At<const void*>(source, 0x4);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452c60, nfs::attrib::DiffersFromSource);
NFS_DIAGNOSTIC_CODE(0x00452c60, nfs::attrib::DiffersFromSource);
