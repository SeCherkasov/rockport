#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RunningNotHeld, EA library unit 02.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A3400. One while the lowest bit of the flag word stands and bit fifteen
// does not.
int NFS_THISCALL RunningNotHeld_7a3400(void* /*self*/) {
    const void* const holder = Global<const void*>(NFS_AT(bss_0091CF90));
    const unsigned bits = At<unsigned>(holder, 0x12c);
    if ((bits & 0x1u) == 0u) {
        return 0;
    }
    if (((bits >> 15) & 0x1u) != 0u) {
        return 0;
    }
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3400, nfs::frontend::RunningNotHeld_7a3400);
NFS_DIAGNOSTIC_CODE(0x007a3400, nfs::frontend::RunningNotHeld_7a3400);
