#include "game/render/particles/xbox360_particles.h"
#include "game/array/element_lifetime.h"
#include "game/memory/legacy/memory.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/memory/runtime_memory.h"
#include "game/render/particles/emittersystem.h"
#include "game/runtime/exit_registry.h"
#include "game/containers/linked_list.h"
#include "game/stl/lists/listlink.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL Drain_50a600(void*); }

namespace nfs::render {
constinit EmitterSystem g_emitterSystem{};

namespace {
using EmitterHeadNode = stl::NodeOf<stl::Node18>;
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// Existing array helpers retain their construction/destruction callbacks.
using DestroyRingsFn = void NFS_STDCALL(void*, unsigned, int, void*);
using ReserveLibrariesFn = void NFS_THISCALL(void*, unsigned);
using EraseTreeFn = void* NFS_THISCALL(void*, void**, void*, void*);

template<void* (*AllocateHead)()>
void InitializeTree(EmitterLookupTree& tree) {
    tree.head = AllocateHead();
    At<unsigned char>(tree.head, offsetof(EmitterHeadNode, is_nil)) = 1;
    At<void*>(tree.head, offsetof(EmitterHeadNode, parent)) = tree.head;
    At<void*>(tree.head, offsetof(EmitterHeadNode, left)) = tree.head;
    At<void*>(tree.head, offsetof(EmitterHeadNode, right)) = tree.head;
    tree.size = 0;
}

template <unsigned kErase>
void ReleaseTree(EmitterLookupTree* tree) {
    void* const head = tree->head;
    void* position;
    CodeAt<EraseTreeFn>(kErase)(tree, &position, static_cast<::nfs::stl::NodeOf<::nfs::stl::Node18>*>(head)->left,
                                  head);
    void* const node = tree->head;
    if (node != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, node, 0x18u, nullptr);
    }
    tree->head = nullptr;
    __asm__ volatile("" ::: "memory");
    tree->size = 0u;
    __asm__ volatile("" ::: "memory");
}


void ReleaseLibraries(EmitterSystem& value) {
    EmitterSystem* const system = &value;
    unsigned char* const begin = system->field_39c;
    const unsigned first = reinterpret_cast<unsigned>(begin);
    const unsigned last = reinterpret_cast<unsigned>(system->field_3a0);
    const unsigned end = reinterpret_cast<unsigned>(system->field_3a4);
    // FastMem needs the producer's exact allocation size. A wrapped or
    // rounded malformed descriptor can return the block to the wrong pool.
    if ((first == 0u && (last != 0u || end != 0u)) ||
        (first != 0u && (last < first || end < last ||
         ((first | last | end) & 3u) != 0u || ((last - first) & 7u) != 0u ||
         ((end - first) & 7u) != 0u || end - first > 0x7ffffff8u))) {
        __builtin_trap();
    }
    if (begin != nullptr) {
        const unsigned bytes = end - first;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, begin,
            bytes, nullptr);
    }
    system->field_39c = nullptr;
    __asm__ volatile("" ::: "memory");
    system->field_3a0 = nullptr;
    __asm__ volatile("" ::: "memory");
    system->field_3a4 = nullptr;
    __asm__ volatile("" ::: "memory");
}

void ReleaseWorldEffects(EmitterSystem& system) {
    void* const list = &system.field_380;
    for (void* node = system.field_380; node != list;
         node = system.field_380) {
        auto* const link = static_cast<::nfs::stl::ListLinkPrefix*>(node);
        void* const after = link->next;
        void* const before = link->previous;
        ::nfs::StoreWord(before, 0, after);
        __asm__ volatile("" ::: "memory");
        ::nfs::StoreWord(after, 4, before);
        __asm__ volatile("" ::: "memory");
        ::nfs::memory::runtime::Release(node);
    }
}
}

void EmitterSystem::InitializeStorage() {
    void* const self = this;
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::array::ConstructElements(
        at + 0x10c, 8u, 0x42,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x00507f90u),
        &::nfs::containers::RingLinks::ClearPooledStorage);

    InitializeTree<&::nfs::containers::AllocateSentinel_5047f0>(emitterDataTree);
    InitializeTree<&::nfs::containers::AllocateSentinel_5048f0>(groupDataTree);

    field_378 = at + 0x378;
    field_37c = at + 0x378;
    field_380 = at + 0x380;
    field_384 = at + 0x380;

    unsigned char* const vector = at + 0x398;
    field_39c = nullptr;
    field_3a0 = nullptr;
    field_3a4 = nullptr;
    field_390 = 0;
    field_394 = 0;
    field_38c = nullptr;
    ::nfs::CodeAt<ReserveLibrariesFn>(0x0050b720u)(vector, 0x190u);

    field_0 = 0;
    ::nfs::FillWords(at + 0x4, 0u, 0x42u);
}

void EmitterSystem::ReleaseStorage() {
    xbox360_particles::ReleaseStorage();
    void* const self = this;
    auto* const system = static_cast<EmitterSystem*>(self);
    ReleaseLibraries(*system);
    ReleaseWorldEffects(*system);
    stl::Drain_50a600(&field_378);
    ReleaseTree<0x0050b3e0u>(&groupDataTree);
    ReleaseTree<0x0050b260u>(&emitterDataTree);
    ::nfs::array::DestroyElements(reinterpret_cast<void*>(reinterpret_cast<::nfs::Address>(self) + 0x10cu), 8u, 0x42,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(reinterpret_cast<void*>(&::nfs::containers::RingLinks::ClearPooledStorage)));
}

// Startup slot 0x008EA5E0 constructs the shared system before registration.
void ReleaseSharedEmitterStorage() {
    EmitterSystem::Current().ReleaseStorage();
}

int InitializeSharedEmitterStorage() {
    EmitterSystem::Current().InitializeStorage();
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedEmitterStorage);
}

void* NFS_THISCALL Construct_50cae0(void* self) {
    static_cast<EmitterSystem*>(self)->InitializeStorage();
    return self;
}
void NFS_THISCALL Destroy_50c510(void* self) {
    static_cast<EmitterSystem*>(self)->ReleaseStorage();
}
}

NFS_BIND_CODE(0x0050cae0, nfs::render::Construct_50cae0);
NFS_DIAGNOSTIC_CODE(0x0050cae0, nfs::render::Construct_50cae0);
NFS_BIND_CODE(0x0050c510, nfs::render::Destroy_50c510);
NFS_DIAGNOSTIC_CODE(0x0050c510, nfs::render::Destroy_50c510);

NFS_BIND_CODE(0x008863a0, nfs::render::InitializeSharedEmitterStorage);
NFS_DIAGNOSTIC_CODE(0x008863a0, nfs::render::InitializeSharedEmitterStorage);
NFS_BIND_CODE(0x0088e480, nfs::render::ReleaseSharedEmitterStorage);
NFS_DIAGNOSTIC_CODE(0x0088e480, nfs::render::ReleaseSharedEmitterStorage);
