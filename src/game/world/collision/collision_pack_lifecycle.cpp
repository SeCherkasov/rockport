#include "game/world/collision/wcollisionpack.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/world/collision/wcollisionassets.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Existing accepted operations; their implementations remain unchanged.
namespace nfs::world {
}

namespace nfs::world {
namespace {
using PackWord = unsigned __attribute__((may_alias));
using PackListener = void(unsigned, int);
static_assert(sizeof(PackWord) == 4);
static_assert(sizeof(void*) == 4);

// The five storage words and the aligned chunk header are the complete
// 0x18-byte allocation initialized by 77A7D0 and cleared by 772CE0.
struct __attribute__((may_alias)) CollisionPackStorage {
    volatile PackWord unknown00;
    volatile PackWord unknown04;
    volatile PackWord unknown08;
    volatile PackWord unknown0c;
    volatile PackWord unknown10;
    volatile PackWord header;
};
static_assert(sizeof(CollisionPackStorage) == 0x18);
static_assert(offsetof(CollisionPackStorage, header) == 0x14);

volatile PackWord& WordAt(unsigned address) {
    return *reinterpret_cast<volatile PackWord*>(address);
}
unsigned Address(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
unsigned CurrentTable() {
    return Address(::nfs::world::VolatileCollisionWorld().instancePackTable);
}
volatile PackWord& Slot(unsigned table, unsigned key) {
    return WordAt(table + key * 4u);
}
unsigned ListenerCount(WCollisionAssets* assets) {
    return WordAt(Address(assets) + 0x20u);
}
}  // namespace

struct WCollisionAssets::PackLifecycle {
    struct LoadContext {
        WCollisionAssets* owner;
        const PackWord* incomingChunk;
        unsigned header = 0;
        unsigned key = 0;
        CollisionPackStorage* created = nullptr;
    };

    // Count is sampled before the first callback and after every iteration.
    // The listener cursor and the key remain held across callback changes.
    static void NotifyListeners(WCollisionAssets* owner, unsigned key,
                                int loaded, unsigned count) {
        unsigned index = 0;
        unsigned cursor = Address(owner) + 0x24u;
        while (index < count) {
            auto* const listener = reinterpret_cast<PackListener*>(WordAt(cursor));
            if (listener != nullptr) listener(key, loaded);
            count = ListenerCount(owner);
            ++index;
            cursor += 4u;
        }
    }

    static void InitializeAllocatedStorage(LoadContext& state) {
        CollisionPackStorage* const pack = state.created;
        pack->unknown00 = 0;
        pack->unknown04 = 0;
        pack->unknown08 = 0;
        pack->unknown0c = 0;
        pack->unknown10 = 0;
        // 77A830 reloads the genuine original S+4 after allocation, before
        // publishing +0x14. Do not substitute the earlier header input.
        PackWord chunk = *static_cast<const volatile PackWord*>(state.incomingChunk);
        asm volatile("" : "+r"(chunk) : : "memory");
        pack->header = state.header;
        WCollisionPack::BindLoadedGroup(pack, static_cast<int>(chunk));
    }

    static unsigned BuildAndPublish(LoadContext& state) {
        state.created = static_cast<CollisionPackStorage*>(
            memory::FastMem::Global().Allocate(0x18u, nullptr));
        if (state.created != nullptr) InitializeAllocatedStorage(state);
        Slot(CurrentTable(), state.key) = Address(state.created);
        return ListenerCount(state.owner);
    }

    // The native frame's only action, 881BE0, calls the accepted empty
    // Nothing_763830. It does not free a partially built pack. Ordinary C++
    // unwinding therefore needs no resource cleanup or extra state wrapper.
    static void __attribute__((noipa, force_align_arg_pointer))
    LoadIncoming(void* owner, const PackWord* incomingChunk) {
        LoadContext state{static_cast<WCollisionAssets*>(owner), incomingChunk};
        const unsigned table = CurrentTable();
        const unsigned chunk =
            *static_cast<const volatile PackWord*>(state.incomingChunk);
        state.header = (chunk + 0x17u) & ~0xfu;
        state.key = WordAt(state.header + 4u);
        if (Slot(table, state.key) == 0u) {
            const unsigned count = BuildAndPublish(state);
            NotifyListeners(state.owner, state.key, 1, count);
        }
        auto* const pack = reinterpret_cast<void*>(Slot(CurrentTable(), state.key));
        WCollisionPack::FlagInstanceSurfaces(pack);
    }

    static void ClearStorage(CollisionPackStorage* pack) {
        // Preserve the native 0,8,10,4,C store order; +0x14 is not cleared.
        pack->unknown00 = 0;
        pack->unknown08 = 0;
        pack->unknown10 = 0;
        pack->unknown04 = 0;
        pack->unknown0c = 0;
    }

    static void __attribute__((force_align_arg_pointer))
    Unload(WCollisionAssets* owner, unsigned chunk) {
        const unsigned header = (chunk + 0x17u) & ~0xfu;
        const unsigned key = WordAt(header + 4u);
        if (Slot(CurrentTable(), key) == 0u) return;
        NotifyListeners(owner, key, 0, ListenerCount(owner));
        // Listeners may replace both the global table and its selected entry.
        auto* const pack = reinterpret_cast<CollisionPackStorage*>(
            Slot(CurrentTable(), key));
        if (pack != nullptr) {
            ClearStorage(pack);
            memory::FastMem::Global().Free(pack, 0x18u, nullptr);
        }
        Slot(CurrentTable(), key) = 0;
    }
};

// Thiscall1. Borrow the original argument cell: allocation can change S+4
// before BindLoadedGroup receives its later value. The helper realigns its frame.
__attribute__((naked)) void NFS_THISCALL
WCollisionAssets::LoadCollisionPack(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&PackLifecycle::LoadIncoming) : "memory");
}

void NFS_THISCALL __attribute__((force_align_arg_pointer))
WCollisionAssets::UnloadCollisionPack(void* owner, unsigned chunk) {
    PackLifecycle::Unload(static_cast<WCollisionAssets*>(owner), chunk);
}

int WCollisionAssets::HandleLoadMessage(void* message) {
    if (WordAt(Address(message)) != 0x3b801u) return 0;
    auto* const owner = ::nfs::world::VolatileCollisionWorld().root;
    LoadCollisionPack(owner, message);
    return 1;
}

int WCollisionAssets::HandleUnloadMessage(void* message) {
    if (WordAt(Address(message)) != 0x3b801u) return 0;
    auto* const owner = ::nfs::world::VolatileCollisionWorld().root;
    UnloadCollisionPack(owner, Address(message));
    return 1;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0077a7d0, nfs::world::WCollisionAssets::LoadCollisionPack);
NFS_DIAGNOSTIC_CODE(0x0077a7d0, nfs::world::WCollisionAssets::LoadCollisionPack);
NFS_BIND_CODE(0x00772ce0, nfs::world::WCollisionAssets::UnloadCollisionPack);
NFS_DIAGNOSTIC_CODE(0x00772ce0, nfs::world::WCollisionAssets::UnloadCollisionPack);
