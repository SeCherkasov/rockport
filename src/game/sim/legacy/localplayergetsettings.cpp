#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

#include "core/original_data/shared/objects.h"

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006FD1B0. One while the state at +0x2AC stands at four or six.
int NFS_THISCALL StateIsEitherOf_6fd1b0(const void* self) {
    const unsigned state = At<unsigned>(self, 0x2ac);
    if (state == 4u || state == 6u) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006fd1b0, nfs::sim::StateIsEitherOf_6fd1b0);
NFS_DIAGNOSTIC_CODE(0x006fd1b0, nfs::sim::StateIsEitherOf_6fd1b0);
