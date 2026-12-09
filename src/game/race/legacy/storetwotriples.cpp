#include "core/hook.h"
#include "core/original.h"

// StoreTwoTriples, zGameplay.obj.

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

// 0x005DC750. Two triples of words copied into +0x170 and +0x180. Each source
// word is read just before its own store, exactly as the original reads them,
// so a source that overlaps the destination behaves the same way.
void NFS_THISCALL StoreTwoTriples_5dc750(void* self, const void* first,
                                         const void* second) {
    At<unsigned>(self, 0x170) = At<unsigned>(first, 0x0);
    At<unsigned>(self, 0x174) = At<unsigned>(first, 0x4);
    At<unsigned>(self, 0x178) = At<unsigned>(first, 0x8);
    At<unsigned>(self, 0x180) = At<unsigned>(second, 0x0);
    At<unsigned>(self, 0x184) = At<unsigned>(second, 0x4);
    At<unsigned>(self, 0x188) = At<unsigned>(second, 0x8);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dc750, nfs::race::StoreTwoTriples_5dc750);
NFS_DIAGNOSTIC_CODE(0x005dc750, nfs::race::StoreTwoTriples_5dc750);
