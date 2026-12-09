#include "core/hook.h"
#include "core/original.h"

// OrderByWord4, zGameplay.obj.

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

// 0x005DDB20. Order two records by the signed word at +0x04. cdecl, two words.
int OrderByWord4_5ddb20(const void* first, const void* second) {
    return static_cast<int>(At<unsigned>(first, 0x4)) -
           static_cast<int>(At<unsigned>(second, 0x4));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ddb20, nfs::race::OrderByWord4_5ddb20);
NFS_DIAGNOSTIC_CODE(0x005ddb20, nfs::race::OrderByWord4_5ddb20);
