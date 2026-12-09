#include "game/world/triggers/world_publication.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/collision/wcollider.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Existing list, containment and swept-sphere contracts are reused unchanged.
namespace nfs::sweep13 { void NFS_THISCALL WCollisionTriList_clear_all(void*); }
namespace nfs::world { void NFS_THISCALL ResizeZero_781f70(void*, unsigned); }

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using ResizeList = void NFS_THISCALL(void*, unsigned, unsigned);
using ContainsSphere = unsigned char NFS_THISCALL(void*, const unsigned*, unsigned);
using RefreshLists = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) RefreshArguments {
    const unsigned* volatile position;
    volatile Word radius;
    union { volatile Word fullWord; volatile unsigned char full; };
};
static_assert(sizeof(RefreshArguments) == 12);
static_assert(offsetof(RefreshArguments, radius) == 4);
static_assert(offsetof(RefreshArguments, full) == 8);
volatile Word& Field(WCollider* owner, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned char*>(owner) + offset);
}
Word Read(const unsigned* source, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(
        reinterpret_cast<const unsigned char*>(source) + offset);
}
void* List(WCollider* owner, unsigned offset) {
    return reinterpret_cast<unsigned char*>(owner) + offset;
}

// Accepted 76C500 register ABI: EAX previous, EBX start, ESI target,
// EDI centre output; cdecl stack flag/radius/radius output, no used answer.
NFS_PASS_EAX_EBX_ESI_EDI_CDECL_R(3, void, SweepColliderBounds,
    ([[maybe_unused]] unsigned flag, [[maybe_unused]] unsigned radius,
     [[maybe_unused]] void* radiusOut, [[maybe_unused]] void* previous,
     [[maybe_unused]] void* start, [[maybe_unused]] void* target,
     [[maybe_unused]] void* centreOut), 0x0076c500u)
}  // namespace

struct WCollider::RefreshOperation {
    WCollider* owner;
    RefreshArguments& original;
    const unsigned* position = nullptr;
    unsigned mask = 0;

    bool WorldHasCollision() const {
        const auto world = *reinterpret_cast<const volatile Word*>(NFS_AT(publishedWorldState));
        return *reinterpret_cast<const volatile Word*>(world + 0x14u) != 0;
    }
    __attribute__((force_align_arg_pointer))
    void ClearDormantLists() {
        CodeAt<ResizeList>(0x00780ba0u)(List(owner, 0x3c), 0u, 0u);
        sweep13::WCollisionTriList_clear_all(List(owner, 0x5c));
        ResizeZero_781f70(List(owner, 0x4c), 0u);
        CodeAt<ResizeList>(0x00780a20u)(List(owner, 0x70), 0u, 0u);
    }
    __attribute__((force_align_arg_pointer))
    void SelectCollisionLists() {
        // Native retains this mask across containment; +88 is read again only
        // after both list callbacks when deciding whether to publish bounds.
        const unsigned wanted = Field(owner, 0x88);
        const auto useContainment = static_cast<const volatile WCollider*>(owner)->field_80;
        mask = wanted & 0x10u;
        position = original.position;
        if (useContainment == 0 ||
            CodeAt<ContainsSphere>(0x00763000u)(owner, position, original.radius) == 0)
            mask |= wanted & 0xcu;
    }
    void PublishCurrentBounds() {
        Field(owner, 0x00) = Read(position, 0);
        Field(owner, 0x04) = Read(position, 4);
        Field(owner, 0x08) = Read(position, 8);
        Field(owner, 0x0c) = original.radius;
    }
    __attribute__((force_align_arg_pointer))
    void SweepBounds() {
        const unsigned radius = original.radius;
        const unsigned flag = static_cast<const volatile WCollider*>(owner)->field_80;
        SweepColliderBounds(flag, radius, List(owner, 0x2c), List(owner, 0x30),
                            List(owner, 0x10), owner, List(owner, 0x20));
        // The register adapter temporarily uses EDI as output. Native reloads
        // the original caller's position cell after this callback (789F92).
        position = original.position;
    }
    void PublishUnsweptBounds() {
        // Preserve FLDS/FMUL/FSTPS, its one F32 boundary, and the interleaved
        // raw centre loads/stores. In particular this is not a float bit-copy.
        Word first, second, third;
        const auto* factor = reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat1p1));
        asm volatile("flds %[radius]\n\tmovl 0(%[owner]),%[first]\n\t"
                     "fmuls %[factor]\n\tmovl %[first],32(%[owner])\n\t"
                     "movl 4(%[owner]),%[second]\n\tfstps 44(%[owner])\n\t"
                     "movl 8(%[owner]),%[third]\n\tmovl %[second],36(%[owner])\n\t"
                     "movl %[third],40(%[owner])"
            : [first] "=&r"(first), [second] "=&r"(second), [third] "=&r"(third)
            : [radius] "m"(original.radius), [factor] "m"(*factor), [owner] "r"(owner)
            : "memory", "st");
    }
    void PublishFullHistory() {
        // Each triple is a separate read/store sequence: position may alias
        // a destination, and list callbacks can have changed its contents.
        Field(owner, 0x30) = Read(position, 0);
        Field(owner, 0x34) = Read(position, 4);
        Field(owner, 0x38) = Read(position, 8);
        Field(owner, 0x10) = Read(position, 0);
        Field(owner, 0x14) = Read(position, 4);
        const unsigned last = Read(position, 8);
        const unsigned radius = original.radius;
        Field(owner, 0x18) = last;
        Field(owner, 0x1c) = radius;
    }
    __attribute__((force_align_arg_pointer))
    void RefreshSelectedLists() {
        owner->ClearSelectedLists(static_cast<unsigned char>(mask));
        CodeAt<RefreshLists>(0x00781670u)(owner, mask);
        if (mask == Field(owner, 0x88)) {
            PublishCurrentBounds();
            if (original.full != 0) SweepBounds();
            else PublishUnsweptBounds();
        }
        CodeAt<RefreshLists>(0x00789320u)(owner, mask);
    }
    __attribute__((force_align_arg_pointer))
    static void RunIncoming(WCollider* owner, RefreshArguments* original) {
        RefreshOperation operation{owner, *original};
        // The dormant path does not read any of the three incoming words.
        if (!operation.WorldHasCollision()) {
            operation.ClearDormantLists();
            return;
        }
        operation.SelectCollisionLists();
        if (operation.mask != 0) operation.RefreshSelectedLists();
        if (operation.original.full != 0) operation.PublishFullHistory();
    }
};

// Genuine original S+4/S+8/S+12 homes stay borrowed through every callback.
__attribute__((naked)) void NFS_THISCALL WCollider::Refresh(
    void*, const unsigned*, unsigned, unsigned char) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : "i"(&RefreshOperation::RunIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00789ec0, nfs::world::WCollider::Refresh);
NFS_DIAGNOSTIC_CODE(0x00789ec0, nfs::world::WCollider::Refresh);
