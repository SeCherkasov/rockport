#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"


namespace nfs::shape15 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A circular list emptied: every node is unlinked from its two neighbours and
// then let go, and the head is read again each time round rather than followed,
// because letting a node go is free to move what the head points at.
template <auto Target>
void NFS_THISCALL ClearRing(void* self) {
    void* node = At<void*>(self, 0);
    while (node != self) {
        void* const next = At<void*>(node, 0);
        void* const previous = At<void*>(node, 4);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        Target(node);
        node = At<void*>(self, 0);
    }
}

}  // namespace nfs::shape15

namespace {

NFS_BIND_CODE(0x0044e0f0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_DIAGNOSTIC_CODE(0x0044e0f0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_BIND_CODE(0x0044e5c0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_DIAGNOSTIC_CODE(0x0044e5c0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_BIND_CODE(0x0044eab0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_DIAGNOSTIC_CODE(0x0044eab0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_BIND_CODE(0x0044eaf0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_DIAGNOSTIC_CODE(0x0044eaf0, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);

}  // namespace
