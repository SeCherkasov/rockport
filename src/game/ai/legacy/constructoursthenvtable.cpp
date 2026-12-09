#include "core/hook.h"

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A comparator over one field: one for the first being the greater, minus one
// for anything else, a number that is no number included.
template <unsigned Field>
int CompareFieldGreater(void* first, void* second) {
    return (At<float>(first, Field) > At<float>(second, Field)) ? 1 : -1;
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x0040ab90, nfs::shape27::CompareFieldGreater<0x8u>);
NFS_DIAGNOSTIC_CODE(0x0040ab90, nfs::shape27::CompareFieldGreater<0x8u>);
