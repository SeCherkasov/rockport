#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A constant is put in a field of the first argument.
template <unsigned Field, unsigned Value>
void* StoreConstInFirst(void* a) {
    At<unsigned>(a, Field) = Value;
    return a;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00848610, nfs::shape9::StoreConstInFirst<0x4d8u, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x00848610, nfs::shape9::StoreConstInFirst<0x4d8u, 0x1u>);

}  // namespace
