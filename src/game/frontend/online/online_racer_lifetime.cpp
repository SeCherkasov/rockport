#include "game/containers/ordered_tree_cursor.h"
#include "game/frontend/online/onlineracer.h"
#include "game/thread/system_mutex.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::stl {
void NFS_THISCALL EraseSubtree_74ca20(void* self, void* root);
}

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x007EC1B2 RealSystem::Mutex::Destroy, 0x0073FB50 (tree iterator
// increment), 0x0075F190: thiscall, no stack words.
using This760a50Fn = void NFS_THISCALL(void* self);
// 0x0074CA20 (erase a subtree): thiscall, ret 0x4.
using Erase760a50Fn = void NFS_THISCALL(void* tree, void* node);
// 0x00760A50, 195 bytes. Tears down a node: destroy and free its mutex
// (+0xF90, 0x1C bytes), destroy every child held in its map (+0xF6C,
// payload +0x10 of each tree node, recursively through this very
// address), clear the map and free it (0x0C bytes). thiscall, ret.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineRacer::Destroy(void* self) {
    ::nfs::thread::SystemMutex::Destroy(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
    void* const mutex = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90;
    if (mutex != nullptr) {
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, mutex, 0x1cu, nullptr);
    }
    if (static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c == nullptr) {
        return;
    }
    void* it = *At<void**>(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c, 0x4u);
    while (it != At<void*>(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c, 0x4u)) {
        void* const child = At<void*>(it, 0x10u);
        if (child != nullptr) {
            OnlineRacer::Destroy(child);
            ::nfs::memory::runtime::Release(child);
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&it)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    }
    void* const map = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c;
    ::nfs::Named<Erase760a50Fn>(&::nfs::stl::EraseSubtree_74ca20)(
        map, At<void*>(At<void*>(map, 0x4u), 0x4u));
    void* const head = At<void*>(map, 0x4u);
    At<void*>(head, 0x4u) = head;
    At<unsigned>(map, 0x8u) = 0;
    At<void*>(At<void*>(map, 0x4u), 0x0u) = At<void*>(map, 0x4u);
    void* const tail = At<void*>(map, 0x4u);
    At<void*>(tail, 0x8u) = tail;
    void* const owned = static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c;
    if (owned != nullptr) {
        ::nfs::CodeAt<This760a50Fn>(0x0075f190u)(owned);
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, owned, 0xcu, nullptr);
    }
}

// 0x00734C20: scalar delete using the runtime allocator.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL OnlineRacer::DeleteRuntime(void* self, unsigned flags) {
    OnlineRacer::Destroy(self);
    if ((flags & 1) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

// 0x00760CB0: scalar delete using HeapFree; this allocator is distinct.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL OnlineRacer::DeleteHeap(void* self, unsigned flags) {
    OnlineRacer::Destroy(self);
    if ((flags & 1u) != 0) {
        ::nfs::memory::HeapFree(self);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00760a50, nfs::frontend::OnlineRacer::Destroy);
NFS_DIAGNOSTIC_CODE(0x00760a50, nfs::frontend::OnlineRacer::Destroy);
// Original 0x00760CA0 is a same-receiver relay to Destroy. Its EAX residue
// has no proven semantic result; the known clients consume no reply.
NFS_BIND_CODE(0x00760ca0, nfs::frontend::OnlineRacer::Destroy);
NFS_DIAGNOSTIC_CODE(0x00760ca0, nfs::frontend::OnlineRacer::Destroy);
NFS_BIND_CODE(0x00734c20, nfs::frontend::OnlineRacer::DeleteRuntime);
NFS_DIAGNOSTIC_CODE(0x00734c20, nfs::frontend::OnlineRacer::DeleteRuntime);
NFS_BIND_CODE(0x00760cb0, nfs::frontend::OnlineRacer::DeleteHeap);
NFS_DIAGNOSTIC_CODE(0x00760cb0, nfs::frontend::OnlineRacer::DeleteHeap);
