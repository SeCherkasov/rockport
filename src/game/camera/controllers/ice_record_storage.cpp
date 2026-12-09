#include "game/array/element_lifetime.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::camera {
namespace {
using RecordDestructor = void NFS_THISCALL(void*);
using DestroyArray = void NFS_STDCALL(void*, unsigned, int, RecordDestructor*);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct RecentTrackHistory {
    static constexpr unsigned kCapacity = 3;
    volatile unsigned next;
    const void* volatile tracks[kCapacity];
};
static_assert(offsetof(RecentTrackHistory, tracks) == 4);
static_assert(sizeof(RecentTrackHistory) == 0x10);

RecentTrackHistory& RecentTracks() {
    static constinit RecentTrackHistory history{};
    return history;
}

// Both native destructors publish prev.next, push the released node, then
// publish next.previous. The fresh head read still belongs to that packet.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
ICENode* UnlinkAndRelease(ICELinks& head, ICENode* node) {
    const volatile unsigned frameAnchor = 0;
    ICENode* next;
    asm volatile("lea %[frame],%%eax\n\t"
                 "mov (%%edi),%%ecx\n\t"
                 "mov 4(%%edi),%%edx\n\t"
                 "mov %%ecx,(%%edx)\n\t"
                 "push %%edi\n\t"
                 "mov %%edx,4(%%ecx)\n\t"
                 "call %P[release]\n\t"
                 "mov (%%esi),%%eax\n\t"
                 "add $4,%%esp"
                 : "=a"(next)
                 : "S"(&head), "D"(node), [frame] "m"(frameAnchor),
                   [release] "i"(&memory::runtime::Release)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return next;
}

void DestroyRing(ICELinks& links) {
    auto* const sentinel = reinterpret_cast<ICENode*>(&links);
    ICENode* node = links.next;
    while (node != sentinel) node = UnlinkAndRelease(links, node);
}

void ReleaseRecordArray(ICERecord* data) {
    if (data == nullptr) return;
    const unsigned blockAddress = reinterpret_cast<unsigned>(data) - 4u;
    auto* const block = reinterpret_cast<void*>(blockAddress);
    const int count = *reinterpret_cast<const volatile int*>(block);
    // The accepted guarded iterator owns reverse traversal and native unwind;
    // its four-word stdcall packet contains our exact thiscall0 callback.
    ::nfs::array::DestroyElements(data, sizeof(ICERecord), count,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&DestroyICERecordNodes));
    memory::runtime::Release(block);
}
}  // namespace

void ICERecord::DestroyNodes() {
    // Array destruction releases every node; ClearNodes has a distinct
    // ownership policy and resets linkedCount. This path does neither.
    DestroyRing(links);
}

ICENodePool* ICENodePool::Initialize() {
    auto* const sentinel = reinterpret_cast<ICENode*>(&links);
    count = 0;
    links.next = sentinel;
    links.previous = sentinel;
    return this;
}

void ICENodePool::DestroyNodes() {
    DestroyRing(links);
}

bool ICEManager::WasTrackRecentlyUsed(const void* track) {
    for (const auto& previous : RecentTracks().tracks) {
        if (previous == track) return true;
    }
    return false;
}

unsigned ICEManager::RememberTrack(const void* track) {
    auto& history = RecentTracks();
    const unsigned slot = history.next;
    history.tracks[slot] = track;
    const unsigned advanced = slot + 1u;
    history.next = advanced;
    // The original publishes the increment before wrapping, and returns it.
    if (__builtin_bit_cast(int, advanced) >= static_cast<int>(RecentTrackHistory::kCapacity)) {
        history.next = 0;
    }
    return advanced;
}

unsigned ICEManager::ClearRecentTracks() {
    auto& history = RecentTracks();
    history.next = 0;
    for (auto& track : history.tracks) track = nullptr;
    return 0;
}

int ICEManager::InitializeAtStartup() {
    // 0x00884FE0, the initializer at table slot 0x008EA1FC.
    NFS_OBJ(iceManagerStorage, .field_60) =
        str::Hash(reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    NFS_OBJ(iceManagerStorage, .field_64[0]) = '\0';
    NFS_OBJ(iceManagerStorage, .field_24) = nullptr;
    ClearRecentTracks();
    NFS_OBJ(iceManagerStorage, .field_72) = 0;
    NFS_OBJ(iceManagerStorage, .field_74) = 0xffffffffu;
    NFS_OBJ(iceManagerStorage, .field_78) = 0;
    return runtime::ExitRegistry::RegisterAtExit(ReleaseGlobalTables);
}

void ICEManager::ReleaseGlobalTables() {
    reinterpret_cast<ICEManager*>(NFS_AT(iceManagerStorage))->ReleaseTables();
}

void ICEManager::ReleaseTables() {
    // Each pointer is fetched only after the previous destructor/free returns.
    // Counts are stored in the allocation headers, not the manager fields.
    ReleaseRecordArray(groupRecords);
    ReleaseRecordArray(kind1Records);
    ReleaseRecordArray(fallbackRecords);
    ReleaseRecordArray(playbackRecords);
    ICENodePool* const pool = nodePool;
    if (pool != nullptr) {
        pool->DestroyNodes();
        memory::runtime::Release(pool);
    }
}

void NFS_THISCALL DestroyICERecordNodes(void* self) {
    static_cast<ICERecord*>(self)->DestroyNodes();
}
ICENodePool* NFS_THISCALL InitializeICENodePool(ICENodePool* self) {
    return self->Initialize();
}
void NFS_THISCALL DestroyICENodePool(void* self) {
    static_cast<ICENodePool*>(self)->DestroyNodes();
}
void NFS_THISCALL ReleaseICETables(ICEManager* self) {
    self->ReleaseTables();
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046E0B0, nfs::camera::ICEManager::WasTrackRecentlyUsed);
NFS_DIAGNOSTIC_CODE(0x0046E0B0, nfs::camera::ICEManager::WasTrackRecentlyUsed);
NFS_BIND_CODE(0x0046E0E0, nfs::camera::ICEManager::ClearRecentTracks);
NFS_DIAGNOSTIC_CODE(0x0046E0E0, nfs::camera::ICEManager::ClearRecentTracks);
NFS_BIND_CODE(0x0046E100, nfs::camera::ICEManager::ClearRecentTracks);
NFS_DIAGNOSTIC_CODE(0x0046E100, nfs::camera::ICEManager::ClearRecentTracks);
NFS_BIND_CODE(0x0046E120, nfs::camera::ICEManager::RememberTrack);
NFS_DIAGNOSTIC_CODE(0x0046E120, nfs::camera::ICEManager::RememberTrack);
NFS_BIND_CODE(0x0047CAE0, nfs::camera::DestroyICERecordNodes);
NFS_DIAGNOSTIC_CODE(0x0047CAE0, nfs::camera::DestroyICERecordNodes);
NFS_BIND_CODE(0x0047CB50, nfs::camera::InitializeICENodePool);
NFS_DIAGNOSTIC_CODE(0x0047CB50, nfs::camera::InitializeICENodePool);
NFS_BIND_CODE(0x0047CB70, nfs::camera::DestroyICENodePool);
NFS_DIAGNOSTIC_CODE(0x0047CB70, nfs::camera::DestroyICENodePool);
NFS_BIND_CODE(0x00483BE0, nfs::camera::ReleaseICETables);
NFS_DIAGNOSTIC_CODE(0x00483BE0, nfs::camera::ReleaseICETables);
NFS_BIND_CODE(0x00884FE0, nfs::camera::ICEManager::InitializeAtStartup);
NFS_DIAGNOSTIC_CODE(0x00884FE0, nfs::camera::ICEManager::InitializeAtStartup);
NFS_BIND_CODE(0x0088E060, nfs::camera::ICEManager::ReleaseGlobalTables);
NFS_DIAGNOSTIC_CODE(0x0088E060, nfs::camera::ICEManager::ReleaseGlobalTables);
