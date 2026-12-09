#include "game/array/element_lifetime.h"
#include "game/world/legacy/tsmemorypool.h"
#include "game/world/streaming/streaming_memory_override.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void bSetMemoryPoolOverrideInfo(unsigned, void*);

// Native lifetime callbacks leave entry storage untouched. The constructor
// additionally returns the entry pointer in EAX, unused by ConstructElements.
__attribute__((naked, noipa)) void NFS_THISCALL PreservePoolEntryOnConstruction(void*) {
    asm volatile("movl %ecx, %eax\n\tret");
}
__attribute__((naked, noipa)) void NFS_THISCALL PreservePoolEntryOnDestruction(void*) {
    asm volatile("ret");
}

namespace {
struct __attribute__((may_alias)) PoolLink {
    PoolLink* next;
    PoolLink* previous;

    void Initialize() {
        volatile PoolLink& head = *this;
        head.next = this;
        head.previous = this;
    }
    void Append(PoolLink* item, bool nextFirst) {
        PoolLink* const tail = static_cast<volatile PoolLink*>(this)->previous;
        static_cast<volatile PoolLink*>(tail)->next = item;
        static_cast<volatile PoolLink*>(this)->previous = item;
        if (nextFirst) {
            static_cast<volatile PoolLink*>(item)->next = this;
            static_cast<volatile PoolLink*>(item)->previous = tail;
        } else {
            static_cast<volatile PoolLink*>(item)->previous = tail;
            static_cast<volatile PoolLink*>(item)->next = this;
        }
    }
    void Unlink() {
        PoolLink* const after = static_cast<volatile PoolLink*>(this)->next;
        PoolLink* const before = static_cast<volatile PoolLink*>(this)->previous;
        static_cast<volatile PoolLink*>(before)->next = after;
        static_cast<volatile PoolLink*>(after)->previous = before;
    }
    void Clear() {
        PoolLink* item = static_cast<volatile PoolLink*>(this)->next;
        while (item != this) {
            item->Unlink();
            memory::runtime::Release(item);
            item = static_cast<volatile PoolLink*>(this)->next;
        }
    }
};
struct __attribute__((may_alias)) PoolEntry {
    PoolLink links;
    void* memory;
    unsigned size;
    unsigned char taken;
    char name[0x20];
    unsigned char unk_31[3];
};
static_assert(sizeof(PoolEntry) == 0x34);
static_assert(offsetof(PoolEntry, name) == 0x11);
struct __attribute__((may_alias)) OverrideInfo {
    const char* name;
    TSMemoryPool* owner;
    void* memory;
    unsigned size;
    unsigned callbacks[4];
};
static_assert(sizeof(OverrideInfo) == 0x20);
PoolLink& FreeNodes(TSMemoryPool& owner) {
    return *reinterpret_cast<PoolLink*>(&owner.field_20);
}
PoolLink& TakenNodes(TSMemoryPool& owner) {
    return *reinterpret_cast<PoolLink*>(&owner.field_28);
}
PoolEntry* Entries(TSMemoryPool& owner) {
    return reinterpret_cast<PoolEntry*>(owner.entryStorage);
}
// Native 4624A0 is C3: its packet and reply have no observer. Keep the
// preceding bounded name copy and notifications' gates, without an ABI shim.
void Announce(unsigned, const void*, unsigned) {}
bool NotificationsEnabled(TSMemoryPool& owner) {
    return static_cast<volatile TSMemoryPool&>(owner).field_c != 0 &&
        *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0090E674)) != 0;
}
enum class Credit : unsigned { None, FreeRing, TakenRing, Entries };
struct Lifetime {
    TSMemoryPool* owner;
    volatile Credit credit = Credit::None;
};
void ReleaseStage(void*);
void ReleaseOne(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    switch (life.credit) {
    case Credit::Entries:
        life.credit = Credit::TakenRing;
        ::nfs::array::DestroyElements(life.owner->entryStorage, sizeof(PoolEntry),
                                    0xc0, &PreservePoolEntryOnDestruction);
        break;
    case Credit::TakenRing:
        life.credit = Credit::FreeRing;
        TakenNodes(*life.owner).Clear();
        break;
    case Credit::FreeRing:
        life.credit = Credit::None;
        FreeNodes(*life.owner).Clear();
        break;
    case Credit::None:
        break;
    }
}
void ReleaseStage(void* payload) {
    if (static_cast<Lifetime*>(payload)->credit != Credit::None) {
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseStage, payload);
    }
}
struct Construction : Lifetime {
    volatile TSMemoryPoolArguments* incoming;
};
void InitializePool(void* payload) {
    auto& build = *static_cast<Construction*>(payload);
    TSMemoryPool& owner = *build.owner;
    volatile TSMemoryPool& observed = owner;
    volatile TSMemoryPoolArguments& args = *build.incoming;
    FreeNodes(owner).Initialize();
    build.credit = Credit::FreeRing;
    TakenNodes(owner).Initialize();
    build.credit = Credit::TakenRing;
    ::nfs::array::ConstructElements(owner.entryStorage, sizeof(PoolEntry), 0xc0,
        &PreservePoolEntryOnConstruction, &PreservePoolEntryOnDestruction);
    const unsigned initialSize = args.size;
    const unsigned index = args.index;
    const char* const name = args.name;
    observed.totalBytes = initialSize;
    observed.field_c = 1;
    observed.field_14 = initialSize;
    observed.field_18 = initialSize;
    build.credit = Credit::Entries;
    observed.index = index;
    observed.name = name;
    observed.field_10 = 0;
    observed.field_d = 0;
    observed.field_1c = 0;
    for (unsigned i = 0; i != 0xc0; ++i) {
        // Native unroll writes next before previous for four of six nodes.
        FreeNodes(owner).Append(&Entries(owner)[i].links, i % 6u < 4u);
    }
    if (NotificationsEnabled(owner)) {
        struct { TSMemoryPool* owner; char name[0x20]; } notice;
        for (char& byte : notice.name) byte = 0;
        const char* const actualName = args.name;
        notice.owner = &owner;
        str::CopyN(notice.name, actualName, 0x1f);
        Announce(0x19, &notice, sizeof(notice));
    }
    PoolLink* const link = static_cast<volatile PoolLink&>(FreeNodes(owner)).next;
    // The original reads the first formal after the two link loads and
    // before the unlink stores; the size formal is fetched after unlink.
    PoolLink* const before = static_cast<volatile PoolLink*>(link)->previous;
    PoolLink* const after = static_cast<volatile PoolLink*>(link)->next;
    void* const memory = args.memory;
    static_cast<volatile PoolLink*>(before)->next = after;
    static_cast<volatile PoolLink*>(after)->previous = before;
    const unsigned size = args.size;
    auto& entry = *reinterpret_cast<volatile PoolEntry*>(link);
    entry.memory = memory;
    entry.size = size;
    entry.taken = 0;
    str::CopyBounded(const_cast<char*>(entry.name), nullptr, 0x20);
    TakenNodes(owner).Append(link, false);
    if (NotificationsEnabled(owner)) {
        const unsigned actualSize = args.size;
        struct { TSMemoryPool* owner; void* memory; unsigned size; } notice{
            &owner, memory, actualSize};
        Announce(0x1b, &notice, sizeof(notice));
    }
    auto& info = *reinterpret_cast<volatile OverrideInfo*>(owner.overrideStorage);
    // These initial stores are present before the late name/size loads.
    volatile unsigned* words = reinterpret_cast<volatile unsigned*>(owner.overrideStorage);
    for (unsigned i = 0; i != 8; ++i) words[i] = 0;
    const char* const currentName = observed.name;
    const unsigned actualSize = args.size;
    info.name = currentName;
    info.owner = &owner;
    info.memory = memory;
    info.size = actualSize;
    info.callbacks[0] = reinterpret_cast<unsigned>(&AllocateStreamingPoolOverride);
    info.callbacks[1] = reinterpret_cast<unsigned>(&ReleaseStreamingPoolOverride);
    info.callbacks[2] = reinterpret_cast<unsigned>(&ReadStreamingPoolAvailableBytes);
    info.callbacks[3] = CodeAddress(0x0072bc40u);
    bSetMemoryPoolOverrideInfo(observed.index, const_cast<OverrideInfo*>(&info));
    build.credit = Credit::None;
}
void DestroyPool(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    TSMemoryPool& owner = *life.owner;
    TakenNodes(owner).Initialize();
    FreeNodes(owner).Initialize();
    life.credit = Credit::Entries;
    if (NotificationsEnabled(owner)) {
        TSMemoryPool* notice = &owner;
        Announce(0x1a, &notice, sizeof(notice));
    }
    bSetMemoryPoolOverrideInfo(static_cast<volatile TSMemoryPool&>(owner).index, nullptr);
    life.credit = Credit::TakenRing;
    ::nfs::array::DestroyElements(owner.entryStorage, sizeof(PoolEntry), 0xc0,
                                &PreservePoolEntryOnDestruction);
    ReleaseStage(&life);
}
} // namespace

TSMemoryPool* TSMemoryPool::Initialize(volatile TSMemoryPoolArguments& incoming) {
    Construction construction;
    construction.owner = this;
    construction.incoming = &incoming;
    platform::RunWithRuntimeCleanup(InitializePool, ReleaseStage, &construction);
    return this;
}
void TSMemoryPool::Destroy() {
    Lifetime life{this};
    platform::RunWithRuntimeCleanup(DestroyPool, ReleaseStage, &life);
}
__attribute__((noipa)) TSMemoryPool* InitializeStreamingMemoryPoolIncoming(
    TSMemoryPool* owner, volatile TSMemoryPoolArguments* incoming) {
    return owner->Initialize(*incoming);
}
__attribute__((naked)) TSMemoryPool* NFS_THISCALL InitializeStreamingMemoryPool(
    TSMemoryPool*, void*, unsigned, const char*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[initialize]\n\taddl $8, %%esp\n\tleave\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp, 4\n\tret $16\n\t"
        : : [initialize] "i"(&InitializeStreamingMemoryPoolIncoming) : "memory");
}
void NFS_THISCALL DestroyStreamingMemoryPool(TSMemoryPool* owner) {
    owner->Destroy();
}
} // namespace nfs::world
NFS_BIND_CODE(0x0072d670, nfs::world::InitializeStreamingMemoryPool);
NFS_DIAGNOSTIC_CODE(0x0072d670, nfs::world::InitializeStreamingMemoryPool);
NFS_BIND_CODE(0x0072d8c0, nfs::world::DestroyStreamingMemoryPool);
NFS_DIAGNOSTIC_CODE(0x0072d8c0, nfs::world::DestroyStreamingMemoryPool);

NFS_BIND_CODE(0x00727680, nfs::world::PreservePoolEntryOnConstruction);
NFS_DIAGNOSTIC_CODE(0x00727680, nfs::world::PreservePoolEntryOnConstruction);
NFS_BIND_CODE(0x00727690, nfs::world::PreservePoolEntryOnDestruction);
NFS_DIAGNOSTIC_CODE(0x00727690, nfs::world::PreservePoolEntryOnDestruction);
