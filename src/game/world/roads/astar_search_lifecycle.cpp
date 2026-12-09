#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/world/roads/astarsearch.h"
#include "game/world/roads/path_finder_publication.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::sweep06 { float Distance_4100a0(const float*, const float*); }
namespace nfs::sweep13 {
void NFS_THISCALL Destructor_76e220(void*);
void* NFS_THISCALL Constructor_77b9e0(void*);
}
namespace nfs::world {
const char* NFS_STDCALL OtherEndOfLink_76ded0(unsigned, const void*);
unsigned char NFS_THISCALL WRoadNav_GetShortcutNumber(void*);
namespace {
template <class T>
inline volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The two globals the node tables live behind. 0x009B38C0 holds the table of
// twenty-two-byte link records and 0x009B38BC the base the node indices
// inside them are counted from, thirty-two bytes apart -- the same pair
// 0x0076DED0 walks (world/otherendoflink.cpp).

// 0x009B3829: with it clear the navigator's own +0x51 is not carried over.
constexpr auto kShortcutsEnabled = NFS_DATA_LOCATION(bss_009B3829);

// The shared zero used by refusal and the first search-node cost.
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);

// 0x0076FDE0, WRoadNav::GetShortcutNumber, ours
// (world/wroadnavgetshortcutnumber.cpp) -- CodeAt. Thiscall, no stack argument,
// bare ret, answers a byte; 0xFF means the navigator is not on a shortcut.
using ShortcutFn = unsigned char NFS_THISCALL(void* self);

// 0x0076DED0, ours (world/otherendoflink.cpp) -- CodeAt. Stdcall, two stack
// arguments: given a link and one of its ends, it answers the other end.
using OtherEndFn = const char* NFS_STDCALL(unsigned link, const void* end);

void ClearNodeRing(void* head) {
    // Existing pooled-list boundary, thiscall0, bare RET. Its provider stays
    // outside this owner; native own EH actions call this exact entry.
    CodeAt<void NFS_THISCALL(void*)>(0x007711d0u)(head);
}

// One end of a link, by lane. The original spells this out twice, at
// 0x00787EC8 and at 0x00787EF4, which is why the helper is always_inline.
__attribute__((always_inline)) inline const char* LinkEnd(int link, int lane) {
    const unsigned char* const record =
        reinterpret_cast<unsigned char*>(::nfs::world::VolatileRoadNetwork().segments) +
        static_cast<unsigned>(link) * 0x16u;
    const unsigned index =
        At<const unsigned short>(record, static_cast<unsigned>(lane) * 2u);
    return reinterpret_cast<const char*>(::nfs::world::VolatileRoadNetwork().nodes) + (index << 5);
}

// 787F32..787F74: keep each FLD before its intervening WORD publications,
// and hand the computed ST(0) directly to _ftol without a memory round trip.
__attribute__((always_inline)) inline void InitializeHeadNode(
    SearchNode* node, const char* source_entry, int source_link, const volatile float& reach) {
    asm volatile(
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t" // 0x00890968
        "movw $0xffff,8(%%esi)\n\t"
        "movw %%bx,10(%%esi)\n\t"
        "movw 12(%%edi),%%cx\n\t"
        "movw %%cx,12(%%esi)\n\t"
        "fdivs " NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "\n\t" // 0x00905CE4
        "fadds " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n\t" // 0x008933D4
        "call " NFS_ASM_TRUNCATE_X87 "\n\t" // _ftol consumes ST(0)
        "flds %[reach]\n\t"
        "movw %%ax,14(%%esi)\n\t"
        "fdivs " NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "\n\t"
        "fadds " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movw %%ax,16(%%esi)"
        :
        : "S"(node), "D"(source_entry), "b"(source_link), [reach] "m"(reach)
        : "eax", "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The refusal codes of +0x0C.
constexpr unsigned kNoRoute = 3u;
constexpr unsigned kAlreadyWalked = 1u;

__attribute__((always_inline)) inline void PublishPlacementRefusal(
    void* self, const void* target, const float* heading) {
    volatile unsigned temporary[4];
    unsigned target_z;
    // 787E17..787E5E: retain the discarded words' floating-point effects.
    // The non-null heading publishes state 3 before its two FSTPs; the
    // null heading publishes it afterwards. The shortcut refusal skips this.
    asm volatile(
        "test %[heading],%[heading]\n\t"
        "flds (%[target])\n\t"
        "movl 8(%[target]),%[z]\n\t"
        "fchs\n\t"
        "movl %[z],%[target_z]\n\t"
        "fstps %[target_x]\n\t"
        "jz L_astar_refusal_no_heading_%=\n\t"
        "flds (%[heading])\n\tfchs\n\t"
        "flds 8(%[heading])\n\t"
        "movl $3,12(%[self])\n\t"
        "fstps %[heading_z]\n\tfstps %[heading_x]\n\t"
        "jmp L_astar_refusal_done_%=\n\t"
        "L_astar_refusal_no_heading_%=:\n\t"
        "flds %[zero]\n\tflds %[zero]\n\t"
        "fstps %[heading_z]\n\tfstps %[heading_x]\n\t"
        "movl $3,12(%[self])\n\t"
        "L_astar_refusal_done_%=:"
        : [z] "=&r"(target_z), [target_z] "=m"(temporary[0]),
          [target_x] "=m"(temporary[1]), [heading_z] "=m"(temporary[2]),
          [heading_x] "=m"(temporary[3])
        : [self] "r"(self), [target] "r"(target), [heading] "r"(heading),
          [zero] "m"(Global<const float>(NFS_LOCATION_ADDRESS(kZero)))
        : "cc", "memory", "st", "st(1)");
}


// Both distance arguments remain pending across the node-pool allocation.
// First seed: pool load/push PRECEDES FSTP32, as at 787F1A--787F24.
void* AllocateFirstNode(const void* from, const void* target, volatile float& reach) {
    void* node;
    asm volatile(
        "pushl %%ebx\n\tpushl %%esi\n\tcall %P[distance]\n\t"
        "movl %[nodePool], %%eax\n\tpushl %%eax\n\t"
        "fstps (%%edi)\n\tcall %P[allocate]\n\taddl $12, %%esp"
        : "=a"(node)
        : "S"(from), "b"(target), "D"(&reach),
          [distance] "i"(&sweep06::Distance_4100a0),
          [nodePool] "m"(kPathFinderNodePool.VolatileRef()),
          [allocate] "i"(&memory::ObjPool::TakeFreeFrom)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return node;
}
void* AllocateSecondNode(const void* from, const void* target, volatile float& reach) {
    void* node;
    asm volatile(
        "pushl %%ebx\n\tpushl %%esi\n\tcall %P[distance]\n\t"
        "fstps (%%edi)\n\tmovl %[nodePool], %%edx\n\t"
        "pushl %%edx\n\tcall %P[allocate]\n\taddl $12, %%esp"
        : "=a"(node)
        : "S"(from), "b"(target), "D"(&reach),
          [distance] "i"(&sweep06::Distance_4100a0),
          [nodePool] "m"(kPathFinderNodePool.VolatileRef()),
          [allocate] "i"(&memory::ObjPool::TakeFreeFrom)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return node;
}
void InsertSeedNode(AStarSearch* owner, void* node, volatile int& stage) {
    // 787FEE--787FFE transfers raw ownership with both insert words pending.
    asm volatile(
        "leal 0x44(%%esi), %%ecx\n\tpushl %%ebx\n\t"
        "pushl $" NFS_ASM_CODE(7753600) "\n\tmovl $2, (%%edi)\n\t"
        "call " NFS_ASM_CODE(7807824)
        : : "S"(owner), "b"(node), "D"(&stage)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

struct AStarSearch::Lifetime {
    AStarSearch* owner;
    const volatile unsigned* arguments;
    void* source;
    alignas(4) unsigned char navigator[0x2e8];
    volatile int stage;
    void* volatile secondAllocation;
};

void AStarSearch::SeedSearch(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AStarSearch* const self = lifetime.owner;
    auto* const search = static_cast<volatile AStarSearch*>(self);
    void* const nav = lifetime.navigator;
    void* const source = lifetime.source;
    const volatile unsigned* const arguments = lifetime.arguments;
    // 0x00787D18..0x00787D7C. The navigator on the frame takes its mode and
    // four flag bytes from the one handed in; +0x51 travels only while the
    // shortcut switch at 0x009B3829 is set.
    const unsigned char shortcuts = At<const unsigned char>(source, 0x51u);
    const unsigned mode = At<const unsigned>(source, 0x7cu);
    lifetime.stage = 2;
    At<unsigned>(nav, 0x78u) = 2u;
    At<unsigned>(nav, 0x7cu) = mode;
    At<unsigned char>(nav, 0x51u) =
        (shortcuts != 0 &&
         Global<const unsigned char>(NFS_LOCATION_ADDRESS(kShortcutsEnabled)) != 0)
            ? 1u
            : 0u;
    const unsigned char flag53 = At<const unsigned char>(source, 0x53u);
    const unsigned char flag52 = At<const unsigned char>(source, 0x52u);
    const unsigned char flag54 = At<const unsigned char>(source, 0x54u);
    const auto* const allowed = reinterpret_cast<const unsigned char*>(arguments[3]);
    At<unsigned char>(nav, 0x53u) = flag53;
    At<unsigned char>(nav, 0x52u) = flag52;
    At<unsigned char>(nav, 0x54u) = flag54;

    search->field_20 = 0u;
    search->field_24 = 0u;
    search->field_28 = allowed;

    // 0x00787D85..0x00787DAC. A navigator standing on a shortcut publishes
    // its bit in both halves of the mask, and a shortcut the caller's table
    // forbids ends the search before it starts -- but only in mode six.
    const unsigned char shortcut =
        ::nfs::Named<ShortcutFn>(&::nfs::world::WRoadNav_GetShortcutNumber)(source);
    if (shortcut != 0xffu) {
        const unsigned mask = 1u << (shortcut & 0x1fu);
        search->field_20 = mask;
        search->field_24 = mask;
        if (At<const unsigned>(source, 0x7cu) == 6u && allowed != nullptr &&
            allowed[shortcut] == 0) {
            At<unsigned>(self, 0x0cu) = kNoRoute;
            return;
        }
    }

    // 0x00787DB2..0x00787DF3. With no heading the navigator is placed
    // looking down positive x.
    const auto* const heading = reinterpret_cast<const float*>(arguments[2]);
    const float forward[3] = {1.0f, 0.0f, 0.0f};
    const void* const target = reinterpret_cast<const void*>(arguments[1]);
    ::nfs::world::WRoadNav::InitializeAtPoint(
        reinterpret_cast<::nfs::world::WRoadNav*>(nav), reinterpret_cast<unsigned>(target),
        reinterpret_cast<unsigned>(heading != nullptr ? heading : forward),
        0u, 0u);

    // 0x00787DF8..0x00787E0C. The mode is re-read after the placement, as
    // the original re-reads it.
    const bool is_six = At<const unsigned>(source, 0x7cu) == 6u;
    if (At<const unsigned char>(nav, 0x50u) == 0) {
        // 0x00787E0E..0x00787E5E. The discarded FP computations still
        // affect x87 before the navigator is destroyed.
        PublishPlacementRefusal(self, reinterpret_cast<const void*>(arguments[1]), heading);
        return;
    }

    // 0x00787E63..0x00787E8C. The link the aim landed on is published in
    // +0x34 and stamped back into the navigator handed in, whose cookie
    // trail is then asked whether the search has already been there.
    const int link = At<const short>(nav, 0x8eu);
    search->field_34 = link;
    At<unsigned short>(source, 0x2dau) = static_cast<unsigned short>(link);
    const unsigned placed = At<const unsigned>(nav, 0x90u);
    At<unsigned char>(source, 0x2d8u) = 0u;
    At<unsigned>(source, 0x2dcu) = placed;
    const int aimedLink = search->field_34;
    if (WRoadNav::IsSegmentInCookieTrail(
            static_cast<const WRoadNav*>(source), aimedLink, 0)) {
        At<unsigned>(self, 0x0cu) = kAlreadyWalked;
        return;
    }

    // 0x00787EB2..0x00787EE3. The node the aim resolves to, but only when a
    // heading was given: without one there is no lane to resolve through.
    const unsigned char* const records =
        reinterpret_cast<unsigned char*>(::nfs::world::VolatileRoadNetwork().segments);
    const unsigned headingPresent = arguments[2];
    const unsigned char* const aimedRecord = records + aimedLink * 0x16;
    const char* aimedNode = nullptr;
    if (headingPresent != 0) {
        const int lane = At<const signed char>(nav, 0x8cu);
        const unsigned index = At<const unsigned short>(aimedRecord, lane * 2);
        aimedNode = reinterpret_cast<const char*>(::nfs::world::VolatileRoadNetwork().nodes) + (index << 5);
    }
    At<const char*>(self, 0x30u) = aimedNode;

    // 0x00787EE6..0x00787F29. The node the search starts from, its distance
    // to the aim, and a node off the pool to hold the pair.
    const int source_link = At<const short>(source, 0x8eu);
    const char* const source_entry =
        LinkEnd(source_link, At<const signed char>(source, 0x8cu));
    volatile float reach;
    auto* const node = static_cast<SearchNode*>(
        AllocateFirstNode(source_entry, Bytes(self, 0x38u), reach));

    // 0x00787F32..0x00787F7A. The head node: no predecessor, the link it
    // stands on, the node's own tag, nought travelled and the whole distance
    // still to go.
    if (node != nullptr) {
        InitializeHeadNode(node, source_entry, source_link, reach);
    }

    // 0x00787F7E..0x00787F8C. Appended to the circular list at +0x44. The
    // original writes through the answer whether or not the pool gave one,
    // and the null it writes through is one GCC can prove -- hence the
    // barrier, which emits no instruction of its own.
    {
        SearchNodeLink* const tail = At<SearchNodeLink*>(self, 0x48u);
        SearchNode* const inserted =
            node != nullptr ? node : ::nfs::Opaque<SearchNode*>(nullptr);
        tail->next = reinterpret_cast<SearchNodeLink*>(inserted);
        At<SearchNodeLink*>(self, 0x48u) = reinterpret_cast<SearchNodeLink*>(inserted);
        inserted->links.previous = tail;
        inserted->links.next = reinterpret_cast<SearchNodeLink*>(Bytes(self, 0x44u));
    }

    // 0x00787F8E..0x00787FFE. Mode six searches only forwards; every other
    // mode also opens the far end of the starting link, and that one goes
    // into the list in cost order rather than at the tail.
    lifetime.stage = 2;
    if (is_six) {
        return;
    }
    const char* const other = ::nfs::Named<OtherEndFn>(&::nfs::world::OtherEndOfLink_76ded0)(
        static_cast<unsigned>(source_link), source_entry);
    volatile float other_reach;
    void* const second = AllocateSecondNode(other, Bytes(self, 0x38u), other_reach);
    lifetime.secondAllocation = second;
    lifetime.stage = 4;
    const unsigned zero_cost = 0;
    SearchNode* const built =
        second != nullptr
            ? SetupNodeWords(static_cast<SearchNode*>(second), nullptr, other, source_link,
                             &zero_cost, &other_reach)
            : nullptr;
    InsertSeedNode(self, built, lifetime.stage);
}

void AStarSearch::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 4) {
        lifetime.stage = 2;
        void* const block = lifetime.secondAllocation;
        auto* const pool = kPathFinderNodePool.VolatileRef();
        pool->ReleaseObject(block);
    } else if (lifetime.stage == 2) {
        lifetime.stage = 1;
        sweep13::Destructor_76e220(lifetime.navigator);
    } else if (lifetime.stage == 1) {
        lifetime.stage = 0;
        ClearNodeRing(&lifetime.owner->field_4c);
    } else if (lifetime.stage == 0) {
        lifetime.stage = -1;
        ClearNodeRing(&lifetime.owner->field_44);
    }
    ReleaseRemaining(payload);
}
void AStarSearch::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void AStarSearch::Construct(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AStarSearch* const owner = lifetime.owner;
    auto& search = *static_cast<volatile AStarSearch*>(owner);
    search.field_0 = NFS_AT(rdata_008B5C18, 0xc);
    void* const open = &owner->field_44;
    search.field_44 = static_cast<unsigned char*>(open);
    search.field_48 = static_cast<unsigned char*>(open);
    lifetime.stage = 0;
    void* const closed = &owner->field_4c;
    search.field_4c = closed;
    search.closed_previous = closed;
    // Native holds source before constructing the local navigator. Other
    // incoming cells stay borrowed for their individual later reads.
    void* const source = reinterpret_cast<void*>(lifetime.arguments[0]);
    const void* const target = reinterpret_cast<const void*>(lifetime.arguments[1]);
    lifetime.source = source;
    search.result_node = nullptr;
    search.field_2c = source;
    search.field_c = 0;
    search.field_1c = 0;
    search.field_14 = 0;
    search.field_18 = 0;
    At<unsigned>(owner, 0x38) = At<const unsigned>(target, 0);
    At<unsigned>(owner, 0x3c) = At<const unsigned>(target, 4);
    At<unsigned>(owner, 0x40) = At<const unsigned>(target, 8);
    lifetime.stage = 1;
    sweep13::Constructor_77b9e0(lifetime.navigator);
    SeedSearch(payload);
    lifetime.stage = 1;
    sweep13::Destructor_76e220(lifetime.navigator);
    // Successful construction transfers both list credits to the object.
    lifetime.stage = -1;
}
AStarSearch* AStarSearch::InitializeArguments(const volatile unsigned* arguments) {
    Lifetime lifetime;
    lifetime.owner = this;
    lifetime.arguments = arguments;
    lifetime.stage = -1;
    // Map3 is dormant in 787C90: there is no native first-node raw arm.
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &lifetime);
    return this;
}
void AStarSearch::DestroyNodes(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AStarSearch* const owner = lifetime.owner;
    At<unsigned>(owner, 0) = NFS_AT(rdata_008B5C18, 0xc);
    void* const terminal = At<void*>(owner, 0x10);
    lifetime.stage = 1;
    if (terminal != nullptr) {
        memory::ObjPool::ReleaseObjectTo(kPathFinderNodePool.VolatileRef(), terminal);
    }
    ReleaseRemaining(payload);
}
void AStarSearch::Destroy() {
    Lifetime lifetime;
    lifetime.owner = this;
    lifetime.stage = -1;
    platform::RunWithRuntimeCleanup(DestroyNodes, ReleaseRemaining, &lifetime);
}
AStarSearch* AStarSearch::DeleteArgument(const volatile unsigned char& flags) {
    Destroy();
    // 77B6C8 borrows the actual incoming low byte only after destruction.
    if ((flags & 1) != 0) {
        memory::ObjPool::ReleaseObjectTo(kPathFinderSearchPool.VolatileRef(), this);
    }
    return this;
}

struct AStarSearchEntry {
    __attribute__((noipa)) static AStarSearch* Initialize(
        AStarSearch* owner, const volatile unsigned* arguments) {
        return owner->InitializeArguments(arguments);
    }
    __attribute__((noipa)) static AStarSearch* Delete(
        AStarSearch* owner, const volatile unsigned char& flags) {
        return owner->DeleteArgument(flags);
    }
};
__attribute__((naked)) AStarSearch* NFS_THISCALL AStarSearch_AStarSearch(
    [[maybe_unused]] void* self, [[maybe_unused]] void* source,
    [[maybe_unused]] const void* target, [[maybe_unused]] const float* heading,
    [[maybe_unused]] const unsigned char* allowed) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[construct]\n\tleal 8(%%esp), %%esp\n\tret $16"
                 : : [construct] "i"(&AStarSearchEntry::Initialize));
}
void NFS_THISCALL Destroy_773af0(void* self) {
    static_cast<AStarSearch*>(self)->Destroy();
}
__attribute__((naked)) void* NFS_THISCALL Delete_77b6c0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[destroy]\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : [destroy] "i"(&AStarSearchEntry::Delete));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00787c90, nfs::world::AStarSearch_AStarSearch);
NFS_DIAGNOSTIC_CODE(0x00787c90, nfs::world::AStarSearch_AStarSearch);
NFS_BIND_CODE(0x00773af0, nfs::world::Destroy_773af0);
NFS_DIAGNOSTIC_CODE(0x00773af0, nfs::world::Destroy_773af0);
NFS_BIND_CODE(0x0077b6c0, nfs::world::Delete_77b6c0);
NFS_DIAGNOSTIC_CODE(0x0077b6c0, nfs::world::Delete_77b6c0);
