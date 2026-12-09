#include "game/world/collision/wcollisiontrilist.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/collision/wcollider.h"
#include "game/world/collision/collider_queries.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

// Existing registration, reserve and unwind operations keep their contracts.
namespace nfs::stl { void NFS_THISCALL Reserve40_77f970(void*, unsigned); }

namespace nfs::sweep04 { void NFS_THISCALL ReleaseTable_77c6e0(void*); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using Reserve = void NFS_THISCALL(void*, unsigned);
using ReleaseList = void NFS_THISCALL(void*);
struct __attribute__((may_alias)) ConstructionArguments {
    volatile Word owner;
    union { volatile Word wanted; volatile unsigned char wantedByte; };
    volatile Word tag;
};
static_assert(sizeof(ConstructionArguments) == 12);
static_assert(offsetof(ConstructionArguments, wanted) == 4);
static_assert(offsetof(ConstructionArguments, tag) == 8);
static_assert(sizeof(std::uintptr_t) == 4);
volatile Word& Field(WCollider* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned char*>(owner) + offset);
}
void* List(WCollider* owner, unsigned offset) {
    return reinterpret_cast<unsigned char*>(owner) + offset;
}
void CopySeed(WCollider* owner, unsigned offset) {
    Field(owner, offset) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    Field(owner, offset + 4) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    Field(owner, offset + 8) = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}
}  // namespace

struct WCollider::Construction {
    WCollider* owner;
    ConstructionArguments& original;
    volatile unsigned credits = 0;

    __attribute__((force_align_arg_pointer))
    void InitializeBounds() {
        WCollider::RegisterInWorld(owner);
        CopySeed(owner, 0x00); Field(owner, 0x0c) = 0;
        CopySeed(owner, 0x10); Field(owner, 0x1c) = 0;
        CopySeed(owner, 0x20); Field(owner, 0x2c) = 0;
        CopySeed(owner, 0x30);
    }
    void OpenCollisionLists() {
        // Native state0 is armed at7874C6, after the last seed word.
        credits = 1;
        Field(owner, 0x40) = 0; Field(owner, 0x44) = 0; Field(owner, 0x48) = 0;
        Field(owner, 0x50) = 0; Field(owner, 0x54) = 0; Field(owner, 0x58) = 0;
        Field(owner, 0x60) = 0; Field(owner, 0x64) = 0;
        Field(owner, 0x68) = 0; Field(owner, 0x6c) = 0;
        Field(owner, 0x74) = 0; Field(owner, 0x78) = 0; Field(owner, 0x7c) = 0;
    }
    bool PublishIdentity() {
        // These are original incoming cells, deliberately read at different stages.
        const unsigned suppliedOwner = original.owner;
        static_cast<volatile WCollider*>(owner)->field_80 = 0;
        Field(owner, 0x8c) = 0;
        Field(owner, 0x90) = 0;
        const unsigned suppliedTag = original.tag;
        Field(owner, 0x84) = suppliedOwner;
        const unsigned wanted = original.wanted;
        Field(owner, 0x94) = suppliedTag;
        bool primary = (wanted & 8u) != 0;
        asm volatile("" : "+q"(primary) : : "memory");
        // Native state4 owns all four lists and the registered base.
        credits = 5;
        Field(owner, 0x88) = wanted;
        return primary;
    }
    __attribute__((force_align_arg_pointer))
    void ReserveRequestedLists(bool primary) {
        if (primary) {
            CodeAt<Reserve>(0x0077fdf0)(List(owner, 0x3c), 100u);
            CodeAt<Reserve>(0x0077fcf0)(List(owner, 0x5c), 8u);
        }
        // Callbacks may overwrite the caller's original wanted cell.
        if ((original.wantedByte & 4u) != 0)
            stl::Reserve40_77f970(List(owner, 0x4c), 25u);
        if ((original.wantedByte & 0x10u) != 0)
            CodeAt<Reserve>(0x0077fab0)(List(owner, 0x70), 25u);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        construction.InitializeBounds();
        construction.OpenCollisionLists();
        const bool primary = construction.PublishIdentity();
        construction.ReserveRequestedLists(primary);
        construction.credits = 0;
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void ReleaseOne(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        const unsigned credit = construction.credits;
        if (credit == 0) return;
        construction.credits = credit - 1;
        asm volatile("" ::: "memory");
        // FunctionInfo8E63C4/actions882300..882333: reverse construction order.
        switch (credit) {
        case 5: CodeAt<ReleaseList>(0x0077d400)(List(construction.owner, 0x70)); break;
        case 4: WCollisionTriList::Destroy(List(construction.owner, 0x5c)); break;
        case 3: sweep04::ReleaseTable_77c6e0(List(construction.owner, 0x4c)); break;
        case 2: CodeAt<ReleaseList>(0x0077d3c0)(List(construction.owner, 0x3c)); break;
        case 1: WCollider::UnregisterFromWorld(construction.owner); break;
        }
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& construction = *static_cast<Construction*>(payload);
        if (construction.credits != 0)
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Unwind, payload);
    }
    __attribute__((force_align_arg_pointer))
    static WCollider* InitializeIncoming(WCollider* owner, ConstructionArguments* original) {
        Construction construction{owner, *original};
        platform::RunWithRuntimeCleanup(&Run, &Unwind, &construction);
        return owner;
    }
};

// The physical front borrows all three original homes; it never copies the packet.
__attribute__((naked)) WCollider* NFS_THISCALL
WCollider::Construct(void*, void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&Construction::InitializeIncoming) : "memory");
}

int WCollider::IsEmpty() const {
    auto* const owner = const_cast<WCollider*>(this);
    const unsigned first = Field(owner, 0x40);
    if (first != 0) {
        const unsigned distance = Field(owner, 0x44) - first;
        if ((distance & ~3u) != 0) return CollisionListsAreEmpty(1,0); // Native wrapped SUB/SAR2.
    }
    const unsigned second = Field(owner, 0x50);
    if (second == 0) return CollisionListsAreEmpty(0,0);
    const unsigned distance = Field(owner, 0x54) - second;
    const int signedDistance = __builtin_bit_cast(int, distance);
    return CollisionListsAreEmpty(0,static_cast<std::size_t>(signedDistance / 40));
}

struct ColliderConstructionEntries {
    static int NFS_THISCALL IsEmpty(const void* owner) {
        return static_cast<const WCollider*>(owner)->IsEmpty();
    }
};
}  // namespace nfs::world

NFS_BIND_CODE(0x00787420, nfs::world::WCollider::Construct);
NFS_DIAGNOSTIC_CODE(0x00787420, nfs::world::WCollider::Construct);
NFS_BIND_CODE(0x007729d0, nfs::world::ColliderConstructionEntries::IsEmpty);
NFS_DIAGNOSTIC_CODE(0x007729d0, nfs::world::ColliderConstructionEntries::IsEmpty);
