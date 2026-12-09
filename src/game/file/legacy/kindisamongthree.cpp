#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// KindIsAmongThree, zEAXSound2.obj.

namespace nfs::file {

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

// 0x00658970. One when the opening word of the record stands at one of three
// codes.
int KindIsAmongThree_658970(const void* record) {
    const unsigned kind = At<unsigned>(record, 0x0);
    if (kind == 0x34026u || kind == 0x34a07u || kind == 0x34b00u) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00658970, nfs::file::KindIsAmongThree_658970);
NFS_DIAGNOSTIC_CODE(0x00658970, nfs::file::KindIsAmongThree_658970);
