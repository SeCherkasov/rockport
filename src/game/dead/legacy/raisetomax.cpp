#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"

// RaiseToMax, zAI.obj.

namespace nfs::dead {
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

// 0x00403FA0. Each of our three components raised to the other side's, and an
// unordered pair taken as "not greater" -- see the header.
void NFS_THISCALL RaiseToMax(void* self, const void* other) {
    if (!(At<float>(self, 0x0) > At<float>(other, 0x0))) {
        At<float>(self, 0x0) = At<float>(other, 0x0);
    }
    if (!(At<float>(self, 0x4) > At<float>(other, 0x4))) {
        At<float>(self, 0x4) = At<float>(other, 0x4);
    }
    if (!(At<float>(self, 0x8) > At<float>(other, 0x8))) {
        At<float>(self, 0x8) = At<float>(other, 0x8);
    }
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x00403fa0, nfs::dead::RaiseToMax);
NFS_DIAGNOSTIC_CODE(0x00403fa0, nfs::dead::RaiseToMax);
