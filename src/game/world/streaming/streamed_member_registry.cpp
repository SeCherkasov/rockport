#include "game/world/original_data/scenery_effect_slots.h"
#include "game/array/element_lifetime.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/runtime/exit_registry.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/slotpool.h"
#include "game/world/streaming/streamed_member_registry.h"
#include "game/world/streaming/streamed_member_buckets.h"
#include "game/world/effects/skid_set.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/objpool.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::world {
void* NFS_THISCALL Find_6510f0(void*, float, float, float);

namespace streamed_member_buckets {
constinit HeadArray heads{};
constinit CountArray enqueueCounts{};
}  // namespace streamed_member_buckets

struct __attribute__((may_alias)) StreamedMember {
    StreamedLinks links;
    unsigned char unk_08[0x40];
    int bucket;
    unsigned unk_4c, unk_50, unk_54;
    unsigned origin[3];
    unsigned unk_64, distanceBits, unk_6c, unk_70, unk_74, unk_78;
    unsigned char unk_7c[0x18];
    unsigned unk_94;
    unsigned char unk_98[0x0c];
};
struct __attribute__((may_alias)) StreamedSphere {
    unsigned unk_00;
    void* owner;
    unsigned unk_08, unk_0c;
    float center[3];
    float radius;
};
struct __attribute__((may_alias)) StreamedQueryNode {
    StreamedLinks links;
    unsigned unk_08;
    void* owner;
    StreamedSphere* sphere;
    unsigned unk_14, unk_18, unk_1c, unk_20;
};
static_assert(sizeof(StreamedMember) == 0xa4);
static_assert(offsetof(StreamedMember, origin) == 0x58);
static_assert(offsetof(StreamedMember, unk_94) == 0x94);
static_assert(sizeof(StreamedSphere) == 0x20);
static_assert(sizeof(StreamedQueryNode) == 0x24);
static_assert(sizeof(StreamedMemberArguments) == 44);

namespace {

constexpr unsigned MaxStreamedQueryResults = 40;
// The borrowed result list ends with a separate null slot at capacity.
using StreamedQueryResults = void*[MaxStreamedQueryResults + 1];
static_assert(sizeof(StreamedQueryResults) == 0xa4);

constinit StreamedQueryResults streamedQueryResults{};

void** StreamedQueryResultSlots() {
    return streamedQueryResults;
}

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
struct __attribute__((may_alias)) MemberChunkHeader {
    unsigned unk_00, unk_04;
    unsigned version;
    int memberCount;
};
static_assert(sizeof(MemberChunkHeader) == 0x10);

// The packed body starts at the next aligned address after the chunk header.
volatile MemberChunkHeader& ChunkBody(void* chunk) {
    return *reinterpret_cast<volatile MemberChunkHeader*>(
        (reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u);
}

struct __attribute__((may_alias)) ReferenceNode {
    StreamedLinks links;
    void* key;
    void* value;
    unsigned references;
};
static_assert(sizeof(ReferenceNode) == 0x14);

void Append(StreamedLinks* head, StreamedLinks* node) {
    StreamedLinks* const tail = static_cast<volatile StreamedLinks&>(*head).previous;
    static_cast<volatile StreamedLinks&>(*tail).next = node;
    static_cast<volatile StreamedLinks&>(*head).previous = node;
    static_cast<volatile StreamedLinks&>(*node).previous = tail;
    static_cast<volatile StreamedLinks&>(*node).next = head;
}
void Unlink(StreamedLinks* node) {
    StreamedLinks* const next = static_cast<volatile StreamedLinks&>(*node).next;
    StreamedLinks* const previous = static_cast<volatile StreamedLinks&>(*node).previous;
    static_cast<volatile StreamedLinks&>(*previous).next = next;
    static_cast<volatile StreamedLinks&>(*next).previous = previous;
}
bool DistanceIsZero(volatile unsigned& actualDistance) {
    unsigned short status;
    __asm__ volatile("flds %[zero]\n\tflds %[distance]\n\tfucompp\n\t"
        "fnstsw %%ax\n\ttestb $0x44, %%ah\n\tsetnp %%al"
        : "=a"(status)
        : [zero] "m"(Global<float>(NFS_AT_INT(sharedFloatZero))),
          [distance] "m"(actualDistance) : "cc", "st", "st(1)");
    return (status & 0xffu) != 0;
}
bool Contains(volatile unsigned& actualX, const unsigned (&point)[3], StreamedSphere* sphere) {
    unsigned short status;
    __asm__ volatile(
        "flds %[x]\n\tfsubs 16(%[sphere])\n\tfabs\n\t"
        "flds %[y]\n\tfsubs 20(%[sphere])\n\tfabs\n\t"
        "flds %[z]\n\tfsubs 24(%[sphere])\n\tfabs\n\t"
        "flds 28(%[sphere])\n\tfld %%st(1)\n\tfmul %%st(2), %%st\n\t"
        "fld %%st(3)\n\tfmul %%st(4), %%st\n\tfaddp\n\t"
        "fld %%st(4)\n\tfmul %%st(5), %%st\n\tfaddp\n\t"
        "fld %%st(1)\n\tfmul %%st(2), %%st\n\tfcompp\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)\n\tfnstsw %%ax\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)"
        : "=a"(status) : [x] "m"(actualX), [y] "m"(point[1]),
          [z] "m"(point[2]), [sphere] "r"(sphere)
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)");
    return (status & 0x4100u) == 0;
}

// Transport the snapshot as three raw words to the accepted thiscall3 lookup.
[[gnu::naked, gnu::noipa]] void* LookupRaw(void*, unsigned, unsigned, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "movl 8(%%ebp), %%ecx\n\tpushl 20(%%ebp)\n\tpushl 16(%%ebp)\n\t"
        "pushl 12(%%ebp)\n\tcall %P[lookup]\n\t"
        "popl %%ebp\n\t.cfi_def_cfa %%esp, 4\n\t.cfi_restore %%ebp\n\tret"
        : : [lookup] "i"(&Find_6510f0) : "memory");
}
[[gnu::noipa]] StreamedMember* CreateIncoming(volatile StreamedMemberArguments* incoming) {
    return StreamedMemberRegistry::Create(*incoming);
}
[[gnu::noipa]] StreamedQueryNode* AcquireIncoming(void* volatile* incoming) {
    return StreamedMemberRegistry::Acquire(*incoming);
}
[[gnu::noipa]] void* CollectIncoming(volatile StreamedSphereArguments* incoming) {
    return StreamedMemberRegistry::Collect(*incoming);
}
}  // namespace

unsigned StreamedMemberRegistry::LoadChunk(void* chunk) {
    if (Field<unsigned>(chunk, 0) != 0x34250u) return 0;
    auto& body = ChunkBody(chunk);
    if (body.version != 2u) return 1;
    const int count = body.memberCount;
    if (count <= 0) return 1;
    unsigned cursor = reinterpret_cast<unsigned>(&body) + sizeof(MemberChunkHeader);
    for (int left = count; left != 0; --left, cursor += sizeof(StreamedMember)) {
        auto& member = *reinterpret_cast<volatile StreamedMember*>(cursor);
        int bucket = member.bucket;
        if (bucket == 0) {
            if (DistanceIsZero(member.distanceBits)) {
                member.bucket = 5;
                bucket = 5;
            }
        } else if (bucket < 0 || bucket >= 9) {
            continue;
        }
        auto* const head = &streamed_member_buckets::Heads()[bucket];
        auto* const node = reinterpret_cast<StreamedLinks*>(cursor);
        StreamedLinks* const tail = static_cast<volatile StreamedLinks&>(*head).previous;
        // Packed chunks publish next before previous; keep the held bucket for the count.
        static_cast<volatile StreamedLinks&>(*tail).next = node;
        static_cast<volatile StreamedLinks&>(*head).previous = node;
        member.links.next = head;
        member.links.previous = tail;
        volatile unsigned& members = streamed_member_buckets::EnqueueCounts()[bucket];
        members = members + 1u;
    }
    return 1;
}

unsigned StreamedMemberRegistry::UnloadChunk(void* chunk) {
    if (Field<unsigned>(chunk, 0) != 0x34250u) return 0;
    auto& body = ChunkBody(chunk);
    if (body.version != 2u) return 1;
    const int count = body.memberCount;
    if (count <= 0) return 1;
    unsigned cursor = reinterpret_cast<unsigned>(&body) + sizeof(MemberChunkHeader);
    for (int left = count; left != 0; --left, cursor += sizeof(StreamedMember)) {
        Unlink(reinterpret_cast<StreamedLinks*>(cursor));
    }
    // Unloading only detaches borrowed nodes; native does not decrement bucket counts.
    return 1;
}

StreamedMember* StreamedMemberRegistry::Create(volatile StreamedMemberArguments& incoming) {
    auto* const member = static_cast<StreamedMember*>(memory::runtime::Allocate(0xa4));
    auto& out = static_cast<volatile StreamedMember&>(*member);
    const unsigned distance = incoming.distanceBits;
    out.unk_4c = incoming.unk_4c;
    const unsigned at64 = incoming.unk_64;
    __asm__ volatile("" : : "r"(at64) : "memory");
    out.distanceBits = distance;
    const unsigned at6c = incoming.unk_6c;
    __asm__ volatile("" : : "r"(at6c) : "memory");
    out.unk_64 = at64;
    const unsigned* const origin = incoming.origin;
    __asm__ volatile("" : : "r"(origin), "r"(at6c) : "memory");
    out.unk_6c = at6c;
    out.origin[0] = *reinterpret_cast<const volatile unsigned*>(origin);
    out.origin[1] = *reinterpret_cast<const volatile unsigned*>(origin + 1);
    const unsigned z = *reinterpret_cast<const volatile unsigned*>(origin + 2);
    __asm__ volatile("" : : "r"(z) : "memory");
    out.unk_70 = incoming.unk_70;
    out.unk_78 = incoming.unk_78;
    const unsigned at94 = incoming.unk_94;
    __asm__ volatile("" : : "r"(at94) : "memory");
    out.origin[2] = z;
    const unsigned at74 = incoming.unk_74;
    __asm__ volatile("" : : "r"(at74) : "memory");
    out.unk_94 = at94;
    int bucket = incoming.bucket;
    __asm__ volatile("" : "+r"(bucket) : : "memory");
    out.unk_74 = at74;
    out.unk_50 = incoming.unk_50;
    out.bucket = bucket;
    if (bucket == 0) {
        if (DistanceIsZero(incoming.distanceBits)) { bucket = 5; out.bucket = 5; }
    } else if (bucket < 0 || bucket >= 9) {
        return member;
    }
    Append(&streamed_member_buckets::Heads()[bucket], &member->links);
    volatile unsigned& count = streamed_member_buckets::EnqueueCounts()[bucket];
    count = count + 1u;
    return member;
}

unsigned StreamedMemberRegistry::Retain(void* key, void* value) {
    if (key == nullptr || value == nullptr) return 0;
    __asm__ volatile("" : "+r"(key), "+r"(value) : : "memory");
    auto* const head = reinterpret_cast<StreamedLinks*>(NFS_AT_INT(bss_009A3B30));
    for (auto* link = static_cast<volatile StreamedLinks&>(*head).next;
         link != head; link = static_cast<volatile StreamedLinks&>(*link).next) {
        auto& node = *reinterpret_cast<volatile ReferenceNode*>(link);
        if (node.key == key) { node.references = node.references + 1u; return 1; }
    }
    auto* const fresh = static_cast<ReferenceNode*>(reinterpret_cast<::nfs::memory::SlotPool*>(
        Global<void*>(NFS_AT_INT(bss_009A3AC8)))->Allocate());
    if (fresh == nullptr) return 0;
    auto& node = static_cast<volatile ReferenceNode&>(*fresh);
    node.key = key; node.value = value; node.references = 1;
    Append(head, &fresh->links);
    const unsigned current = Global<unsigned>(NFS_AT_INT(bss_009A2DCC));
    const unsigned peak = Global<unsigned>(NFS_AT_INT(bss_009A2DD8));
    const unsigned raised = current + 1u;
    Global<unsigned>(NFS_AT_INT(bss_009A2DCC)) = raised;
    if (__builtin_bit_cast(int, raised) > __builtin_bit_cast(int, peak))
        Global<unsigned>(NFS_AT_INT(bss_009A2DD8)) = raised;
    return 1;
}
void StreamedMemberRegistry::ReleaseReference(void* key) {
    auto* const head = reinterpret_cast<StreamedLinks*>(NFS_AT_INT(bss_009A3B30));
    for (auto* link = static_cast<volatile StreamedLinks&>(*head).next;
         link != head; link = static_cast<volatile StreamedLinks&>(*link).next) {
        auto& node = *reinterpret_cast<volatile ReferenceNode*>(link);
        if (node.key != key) continue;
        const unsigned remaining = node.references - 1u;
        node.references = remaining;
        if (remaining != 0) return;
        Unlink(link);
        memory::ObjPool::ReleaseObjectTo(Global<memory::ObjPool*>(NFS_AT_INT(bss_009A3AC8)), link);
        auto& count = Global<unsigned>(NFS_AT_INT(bss_009A2DCC));
        count = count - 1u;
        return;
    }
}
StreamedQueryNode* StreamedMemberRegistry::Acquire(void* volatile& actualOwner) {
    auto* const node = static_cast<StreamedQueryNode*>(reinterpret_cast<::nfs::memory::SlotPool*>(
        Global<void*>(NFS_AT_INT(bss_009A3AC4)))->Allocate());
    if (node == nullptr) return nullptr;
    for (unsigned i = 0; i != 9; ++i) Field<unsigned>(node, i * 4) = 0;
    auto& out = static_cast<volatile StreamedQueryNode&>(*node);
    out.unk_08 = 0;
    out.owner = actualOwner;
    Append(Global<StreamedLinks*>(NFS_AT_INT(data_009031F4)), &node->links);
    auto& count = Global<unsigned>(NFS_AT_INT(bss_009A2DC8));
    count = count + 1u;
    return node;
}
void StreamedMemberRegistry::Release(StreamedQueryNode* node) {
    if (node == Global<StreamedQueryNode*>(NFS_AT_INT(bss_009A3ACC))) return;
    Unlink(&node->links);
    memory::ObjPool::ReleaseObjectTo(Global<memory::ObjPool*>(NFS_AT_INT(bss_009A3AC4)), node);
    auto& count = Global<unsigned>(NFS_AT_INT(bss_009A2DC8));
    count = count - 1u;
}
void* StreamedMemberRegistry::Collect(volatile StreamedSphereArguments& incoming) {
    auto* point = reinterpret_cast<const volatile unsigned*>(incoming.pointBits);
    const unsigned snapshot[3] = {point[0], point[1], point[2]};
    incoming.pointBits = snapshot[0];
    const unsigned index = static_cast<unsigned>(incoming.index);
    void* const holder = Global<void*>(VisibleSectionManager::Shared().SectionSlotAddress(index));
    if (holder == nullptr) return nullptr;
    void* const owner = Field<void*>(holder, 0x18);
    if (owner == nullptr) return nullptr;
    void* lookup = Field<void*>(owner, 0x18);
    __asm__ volatile("" : "+r"(lookup) : : "memory");
    void* const set = LookupRaw(lookup, incoming.pointBits, snapshot[1], snapshot[2]);
    if (set == nullptr) return nullptr;
    const int count = -static_cast<int>(Field<short>(set, 0x0e));
    auto* const table = Field<unsigned char*>(owner, 0x1c);
    if (count <= 0) return nullptr;
    auto* which = reinterpret_cast<volatile short*>(static_cast<unsigned char*>(set) + 0x1c);
    void** const begin = StreamedQueryResultSlots();
    auto** cursor = begin;
    for (int i = 0; i < count; ++i, ++which) {
        if (cursor >= begin + MaxStreamedQueryResults) break;
        const unsigned offset = static_cast<unsigned>(static_cast<int>(*which)) << 5;
        auto* const sphere = reinterpret_cast<StreamedSphere*>(
            reinterpret_cast<unsigned>(table) + offset);
        if (!Contains(incoming.pointBits, snapshot, sphere)) continue;
        auto* const node = AcquireStreamedQueryNode(static_cast<volatile StreamedSphere&>(*sphere).owner);
        static_cast<volatile StreamedQueryNode&>(*node).sphere = sphere;
        *static_cast<void* volatile*>(cursor++) = node;
    }
    if (cursor == begin) return nullptr;
    *static_cast<void* volatile*>(cursor) = nullptr;
    return begin;
}
void StreamedMemberRegistry::DestroyOwnedNode(void* node) {
    __asm__ volatile("" : "+r"(node) : : "memory");
    Unlink(static_cast<StreamedLinks*>(node));
    SkidSet::DestroyMembership(node);
    memory::ObjPool::ReleaseObjectTo(Global<memory::ObjPool*>(NFS_AT_INT(skidSetPool)), node);
}
void StreamedMemberRegistry::ClearOwnedNodes() {
    auto& head = Global<StreamedLinks>(NFS_AT_INT(bss_009AA4D0));
    while (head.next != reinterpret_cast<StreamedLinks*>(NFS_AT_INT(bss_009AA4D0))) {
        DestroyOwnedNode(head.previous);
    }
}

// These entries borrow original stack cells, rather than copying parameters.
#define STREAMED_BORROWED_FRONT(helper) \
    __asm__ volatile( \
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t" \
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t" \
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tcall %P[target]\n\t" \
        "addl $4, %%esp\n\tpopl %%ebp\n\t.cfi_def_cfa %%esp, 4\n\t" \
        ".cfi_restore %%ebp\n\tret" : : [target] "i"(&helper) : "memory")
[[gnu::naked, gnu::noipa]] StreamedMember* CreateStreamedMember(int, const unsigned*,
    unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned) {
    STREAMED_BORROWED_FRONT(CreateIncoming);
}
[[gnu::naked, gnu::noipa]] StreamedQueryNode* AcquireStreamedQueryNode(void*) {
    STREAMED_BORROWED_FRONT(AcquireIncoming);
}
[[gnu::naked, gnu::noipa]] void* CollectStreamedSpheres(const float*, int) {
    STREAMED_BORROWED_FRONT(CollectIncoming);
}
#undef STREAMED_BORROWED_FRONT
}  // namespace nfs::world

NFS_BIND_CODE(0x0072cb90, nfs::world::CreateStreamedMember);
NFS_DIAGNOSTIC_CODE(0x0072cb90, nfs::world::CreateStreamedMember);
NFS_BIND_CODE(0x0072cc80, nfs::world::StreamedMemberRegistry::Retain);
NFS_DIAGNOSTIC_CODE(0x0072cc80, nfs::world::StreamedMemberRegistry::Retain);
NFS_BIND_CODE(0x0072cd40, nfs::world::AcquireStreamedQueryNode);
NFS_DIAGNOSTIC_CODE(0x0072cd40, nfs::world::AcquireStreamedQueryNode);
NFS_BIND_CODE(0x0072cdc0, nfs::world::CollectStreamedSpheres);
NFS_DIAGNOSTIC_CODE(0x0072cdc0, nfs::world::CollectStreamedSpheres);
NFS_BIND_CODE(0x0072d4e0, nfs::world::StreamedMemberRegistry::DestroyOwnedNode);
NFS_DIAGNOSTIC_CODE(0x0072d4e0, nfs::world::StreamedMemberRegistry::DestroyOwnedNode);
NFS_BIND_CODE(0x0072d510, nfs::world::StreamedMemberRegistry::ClearOwnedNodes);
NFS_DIAGNOSTIC_CODE(0x0072d510, nfs::world::StreamedMemberRegistry::ClearOwnedNodes);
NFS_BIND_CODE(0x0072e030, nfs::world::StreamedMemberRegistry::ReleaseReference);
NFS_DIAGNOSTIC_CODE(0x0072e030, nfs::world::StreamedMemberRegistry::ReleaseReference);
NFS_BIND_CODE(0x0072e080, nfs::world::StreamedMemberRegistry::Release);
NFS_DIAGNOSTIC_CODE(0x0072e080, nfs::world::StreamedMemberRegistry::Release);

NFS_BIND_CODE(0x0072cab0, nfs::world::StreamedMemberRegistry::LoadChunk);
NFS_DIAGNOSTIC_CODE(0x0072cab0, nfs::world::StreamedMemberRegistry::LoadChunk);
NFS_BIND_CODE(0x0072cb40, nfs::world::StreamedMemberRegistry::UnloadChunk);
NFS_DIAGNOSTIC_CODE(0x0072cb40, nfs::world::StreamedMemberRegistry::UnloadChunk);

namespace nfs::world {

namespace {
void NFS_THISCALL InitializeStreamedMemberBucket(void* storage) {
    auto* const links = static_cast<StreamedLinks*>(storage);
    links->next = links;
    links->previous = links;
}

void NFS_THISCALL DestroyStreamedMemberBucket(void* storage) {
    ::nfs::containers::RingLinks::ClearRuntimeStorage<0x0072d010u>(storage);
}

void DestroyStreamedMemberBuckets() {
    ::nfs::array::DestroyElements(
        streamed_member_buckets::Heads(), sizeof(StreamedLinks), streamed_member_buckets::Count,
        DestroyStreamedMemberBucket);
}
}  // namespace

// Native startup slot 0x0088B220 constructs the array before registering cleanup.
int InitializeStreamedMemberBuckets() {
    ::nfs::array::ConstructElements(
        streamed_member_buckets::Heads(), sizeof(StreamedLinks), streamed_member_buckets::Count,
        InitializeStreamedMemberBucket, DestroyStreamedMemberBucket);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyStreamedMemberBuckets);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0088b220, nfs::world::InitializeStreamedMemberBuckets);
NFS_DIAGNOSTIC_CODE(0x0088b220, nfs::world::InitializeStreamedMemberBuckets);
