#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/world/original_data/objects.h"

namespace nfs::shape3 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The head of a singly linked list is walked until the key matches, and the
// handler stored beside it is called with the second argument.
template <auto Head>
unsigned FindAndCall(void* key, void* arg) {
    void* node = *reinterpret_cast<void**>(Head.Address());
    while (node != nullptr) {
        if (At<void*>(node, 0) == key) {
            return reinterpret_cast<unsigned (*)(void*)>(At<void*>(node, 4))(
                arg);
        }
        node = At<void*>(node, 8);
    }
    return 0u;
}

}  // namespace nfs::shape3

namespace {

NFS_BIND_CODE(0x007723b0, nfs::shape3::FindAndCall<NFS_COPY_LOCATION(bss_00913BE4)>);
NFS_DIAGNOSTIC_CODE(0x007723b0, nfs::shape3::FindAndCall<NFS_COPY_LOCATION(bss_00913BE4)>);

}  // namespace
