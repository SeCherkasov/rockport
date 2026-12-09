#include "game/net/sessions/runtime_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Whether the global holds anything.
template <auto Global>
unsigned char GlobalIsSet() {
    return *reinterpret_cast<void**>(Global.Address()) != nullptr ? 1 : 0;
}

// A constant is put in a field of the first argument.
template <unsigned Field, unsigned Value>
void* StoreConstInFirst(void* a) {
    At<unsigned>(a, Field) = Value;
    return a;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00735640, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(networkServerMode)>);
NFS_DIAGNOSTIC_CODE(0x00735640, nfs::shape9::GlobalIsSet<NFS_COPY_LOCATION(networkServerMode)>);
NFS_BIND_CODE(0x00768b70, nfs::shape9::StoreConstInFirst<0x3cu, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x00768b70, nfs::shape9::StoreConstInFirst<0x3cu, 0x0u>);

}  // namespace
