#include "game/frontend/storage/frontend_heap.h"

#include "core/original.h"
#include "game/memory/heap/general_heap.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
template <class T>
struct __attribute__((may_alias)) Cell {
    T value;
};

template <class T>
volatile T& Global(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}
}  // namespace

void* FrontEndHeap::AcquireBackingBlock() {
    void* block = Global<void*>(NFS_AT(bss_0091DCFC));
    if (block == nullptr) {
        const unsigned size = Global<unsigned>(NFS_AT(data_008F5790));
        block = memory::GeneralHeap::Allocate(size, 0);
        Global<void*>(NFS_AT(bss_0091DCFC)) = block;
    }
    return block;
}

void FrontEndHeap::InitializePool(void* block) {
    // Both globals are reloaded after allocating the backing block.
    const unsigned size = Global<unsigned>(NFS_AT(data_008F5790));
    const int index = Global<int>(NFS_AT(data_008F578C));
    memory::GeneralHeap::CreatePool(
        index, reinterpret_cast<unsigned>(block), size,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A2C94)));
}

void FrontEndHeap::ConfigureTracing() {
    const unsigned tracing = Global<unsigned>(NFS_AT(bss_0091DD00));
    const unsigned index = Global<unsigned>(NFS_AT(data_008F578C));
    memory::GeneralHeap::SetTracing(index, tracing != 0 ? 1 : 0);
}

// Native 0x005B0D70: cdecl, no incoming words, bare RET.
void FrontEndHeap::Open() {
    if (Global<int>(NFS_AT(data_008F578C)) == 0) {
        return;
    }
    const int index = memory::GeneralHeap::FindFreePool();
    Global<int>(NFS_AT(data_008F578C)) = index;
    void* const block = AcquireBackingBlock();
    InitializePool(block);
    ConfigureTracing();
}

// Native 0x005B0DE0: the first backing read gates work; freeing uses a fresh
// pointer after ClosePool. Native does not clear the pool index.
void FrontEndHeap::Release() {
    if (Global<void*>(NFS_AT(bss_0091DCFC)) == nullptr) {
        return;
    }
    const int index = Global<int>(NFS_AT(data_008F578C));
    memory::GeneralHeap::ClosePool(index);
    void* const block = Global<void*>(NFS_AT(bss_0091DCFC));
    memory::GeneralHeap::Free(block);
    Global<void*>(NFS_AT(bss_0091DCFC)) = nullptr;
}

}  // namespace nfs::frontend
