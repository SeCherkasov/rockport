#include "core/hook.h"
#include "core/original.h"

// PickScalar, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005DB420. One of two scalars at +0x4488 and +0x448C, chosen by a word.
// Both cells are four bytes, so the answer is narrow and `float` says so.
float NFS_THISCALL PickScalar_5db420(const void* self, unsigned second) {
    if (second == 0u) {
        return At<float>(self, 0x4488);
    }
    return At<float>(self, 0x448c);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005db420, nfs::race::PickScalar_5db420);
NFS_DIAGNOSTIC_CODE(0x005db420, nfs::race::PickScalar_5db420);
