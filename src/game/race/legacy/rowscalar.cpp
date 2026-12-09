#include "core/hook.h"
#include "core/original.h"

// RowScalar, zGameplay.obj.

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

// 0x005DC3A0, 0x005DC680 and 0x005DC3C0. One row of 0x65 entries per second
// index; the first two answer a scalar, the third the word at its own base.
template <unsigned Base>
float NFS_THISCALL RowScalar(const void* self, unsigned first,
                            unsigned second) {
    return At<float>(self, Base + (second * 0x65u + first) * 4u);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dc3a0, nfs::race::RowScalar<0x90u>);
NFS_DIAGNOSTIC_CODE(0x005dc3a0, nfs::race::RowScalar<0x90u>);
NFS_BIND_CODE(0x005dc680, nfs::race::RowScalar<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x005dc680, nfs::race::RowScalar<0x4cu>);
