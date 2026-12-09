#include "core/hook.h"
#include "core/original.h"

// RowWord, zGameplay.obj.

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

unsigned NFS_THISCALL RowWord_5dc3c0(const void* self, unsigned first,
                                     unsigned second) {
    return At<unsigned>(self, 0xd0u + (second * 0x65u + first) * 4u);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dc3c0, nfs::race::RowWord_5dc3c0);
NFS_DIAGNOSTIC_CODE(0x005dc3c0, nfs::race::RowWord_5dc3c0);
