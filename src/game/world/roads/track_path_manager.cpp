#include "game/world/roads/trackpathmanager.h"
#include "game/world/triggers/tunnel_zone_cache.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/roads/trackpathzone.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {

namespace detail {
constinit TrackPathManager trackPathManager{};
}

namespace {
struct __attribute__((packed, may_alias)) TrackBarrierRecord {
    unsigned char unk_00[0x10];
    unsigned char enabled;
    unsigned char unk_11;
    unsigned char active;
    unsigned char unk_13;
    unsigned key;
};
struct __attribute__((packed, may_alias)) BarrierStateNode {
    BarrierStateNode* next;
    unsigned char unk_04[4];
    unsigned key;
    unsigned char unk_0c[5];
    unsigned char active;
};
static_assert(sizeof(TrackPathChunk) == 8);
static_assert(sizeof(TrackBarrierRecord) == 0x18);
static_assert(offsetof(TrackBarrierRecord, enabled) == 0x10);
static_assert(offsetof(TrackBarrierRecord, active) == 0x12);
static_assert(offsetof(TrackBarrierRecord, key) == 0x14);
static_assert(offsetof(BarrierStateNode, key) == 8);
static_assert(offsetof(BarrierStateNode, active) == 0x11);

using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile TrackPathZone& ZoneAt(unsigned address) {
    return *reinterpret_cast<volatile TrackPathZone*>(address);
}
} // namespace

unsigned TrackPathManager::Reset() {
    volatile TrackPathManager& state = *this;
    state.zoneCount = 0;
    state.zoneDataBytes = 0;
    state.zoneRecords = nullptr;
    const unsigned groups = reinterpret_cast<unsigned>(this) + 0xcu;
    for (unsigned word = 0; word < 0x11du; ++word) {
        WordAt(groups + word * 4u) = 0;
    }
    state.field_480 = 0;
    state.barrierRecords = nullptr;
    state.barrierCount = 0;
    TunnelZoneCache::Get().Clear();
    return 0;
}

unsigned TrackPathManager::UnloadChunk(const TrackPathChunk* chunk) {
    const unsigned tag = static_cast<const volatile TrackPathChunk*>(chunk)->tag;
    if (tag == 0x80034147u) {
        Reset();
        attrib::GameplayManager::RefreshCurrentZoneIcons();
        return 1;
    }
    if (tag == 0x3414du) {
        volatile TrackPathManager& state = *this;
        state.barrierRecords = nullptr;
        state.barrierCount = 0;
        return 1;
    }
    return 0;
}

void TrackPathManager::AdoptZoneRecords(const TrackPathChunk* chunk) {
    volatile TrackPathManager& state = *this;
    unsigned cursor = chunk->PayloadAddress();
    state.zoneRecords = reinterpret_cast<unsigned char*>(cursor);
    const unsigned bytes = static_cast<const volatile TrackPathChunk*>(chunk)->payloadBytes;
    state.zoneDataBytes = bytes;
    unsigned end = cursor + bytes;
    state.zoneCount = 0;
    while (cursor < end) {
        const unsigned count = state.zoneCount;
        state.zoneCount = count + 1u;
        const int step = ZoneAt(cursor).recordBytes;
        const unsigned nextBytes = state.zoneDataBytes;
        cursor += static_cast<unsigned>(step);
        const unsigned nextBase = reinterpret_cast<unsigned>(state.zoneRecords);
        end = nextBase + nextBytes;
    }
}

unsigned TrackPathManager::LoadChunk(const TrackPathChunk* chunk) {
    const unsigned tag = static_cast<const volatile TrackPathChunk*>(chunk)->tag;
    if (tag == 0x80034147u) {
        const unsigned bytes = static_cast<const volatile TrackPathChunk*>(chunk)->payloadBytes;
        unsigned child = chunk->PayloadAddress();
        const unsigned end = child + bytes;
        while (child != end) {
            const auto* item = reinterpret_cast<const TrackPathChunk*>(child);
            if (static_cast<const volatile TrackPathChunk*>(item)->tag == 0x3414au) {
                AdoptZoneRecords(item);
            }
            const unsigned childBytes = static_cast<const volatile TrackPathChunk*>(item)->payloadBytes;
            child += childBytes + 8u;
        }
        RebuildGroups();
        return 1;
    }
    if (tag == 0x3414du) {
        volatile TrackPathManager& state = *this;
        state.barrierRecords = reinterpret_cast<unsigned char*>(chunk->PayloadAddress());
        const unsigned bytes = static_cast<const volatile TrackPathChunk*>(chunk)->payloadBytes;
        state.barrierCount = static_cast<int>(bytes / 0x18u);
        return 1;
    }
    return 0;
}

int TrackPathManager::LoadRegisteredChunk(void* chunk) {
    return static_cast<int>(Get().LoadChunk(static_cast<const TrackPathChunk*>(chunk)));
}

int TrackPathManager::UnloadRegisteredChunk(void* chunk) {
    return static_cast<int>(Get().UnloadChunk(static_cast<const TrackPathChunk*>(chunk)));
}

void TrackPathManager::RebuildGroups() {
    volatile TrackPathManager& state = *this;
    for (unsigned kind = 0; kind < 15; ++kind) {
        volatile TrackPathGroup& group = state.groups[kind];
        group.count = 0;
        unsigned cursor = reinterpret_cast<unsigned>(state.zoneRecords);
        const unsigned bytes = state.zoneDataBytes;
        unsigned end = cursor + bytes;
        while (cursor < end) {
            if (ZoneAt(cursor).kind == kind) {
                const unsigned count = group.count;
                if (count == 0) group.begin = reinterpret_cast<unsigned char*>(cursor);
                const int step = ZoneAt(cursor).recordBytes;
                group.end = reinterpret_cast<unsigned char*>(cursor + static_cast<unsigned>(step));
                group.count = count + 1u;
            }
            const int step = ZoneAt(cursor).recordBytes;
            const unsigned nextBytes = state.zoneDataBytes;
            cursor += static_cast<unsigned>(step);
            const unsigned nextBase = reinterpret_cast<unsigned>(state.zoneRecords);
            end = nextBase + nextBytes;
        }
    }
    attrib::GameplayManager::RefreshCurrentZoneIcons();
}

void TrackPathManager::ResetZoneVisits() {
    volatile TrackPathManager& state = *this;
    unsigned cursor = reinterpret_cast<unsigned>(state.zoneRecords);
    const unsigned bytes = state.zoneDataBytes;
    unsigned end = cursor + bytes;
    while (cursor < end) {
        const int step = ZoneAt(cursor).recordBytes;
        ZoneAt(cursor).visitInfo = 0;
        const unsigned nextBase = reinterpret_cast<unsigned>(state.zoneRecords);
        cursor += static_cast<unsigned>(step);
        const unsigned nextBytes = state.zoneDataBytes;
        end = nextBase + nextBytes;
    }
}

int TrackPathManager::ClearBarrierFlags() {
    volatile TrackPathManager& state = *this;
    int count = state.barrierCount;
    int index = 0;
    unsigned offset = 0;
    while (index < count) {
        const unsigned base = reinterpret_cast<unsigned>(state.barrierRecords);
        auto* record = reinterpret_cast<volatile TrackBarrierRecord*>(base + offset);
        record->enabled = 0;
        count = state.barrierCount;
        ++index;
        offset += 0x18u;
    }
    return index;
}

unsigned TrackPathManager::EnableBarriers(const char* name) {
    const unsigned key = str::Hash(name);
    volatile TrackPathManager& state = *this;
    int count = state.barrierCount;
    int index = 0;
    unsigned offset = 0;
    while (index < count) {
        const unsigned base = reinterpret_cast<unsigned>(state.barrierRecords);
        auto* record = reinterpret_cast<volatile TrackBarrierRecord*>(base + offset);
        if (record->key == key) {
            record->enabled = 1;
            const unsigned sentinel = NFS_AT(bss_009AB24C);
            auto* node = reinterpret_cast<BarrierStateNode*>(
                WordAt(sentinel));
            unsigned char active = 0;
            while (reinterpret_cast<unsigned>(node) != sentinel) {
                const volatile BarrierStateNode& observed = *node;
                if (observed.key == key) {
                    active = observed.active != 0;
                    break;
                }
                node = observed.next;
            }
            record->active = active;
        }
        count = state.barrierCount;
        ++index;
        offset += 0x18u;
    }
    return key;
}

unsigned NFS_THISCALL ResetTrackPathManager(TrackPathManager* manager) {
    return manager->Reset();
}
unsigned NFS_THISCALL UnloadTrackPathChunk(TrackPathManager* manager, const TrackPathChunk* chunk) {
    return manager->UnloadChunk(chunk);
}
unsigned NFS_THISCALL LoadTrackPathChunk(TrackPathManager* manager, const TrackPathChunk* chunk) {
    return manager->LoadChunk(chunk);
}
int NFS_THISCALL ClearTrackBarrierFlags(TrackPathManager* manager) {
    return manager->ClearBarrierFlags();
}
void NFS_THISCALL RebuildTrackPathGroups(TrackPathManager* manager) {
    manager->RebuildGroups();
}
void NFS_THISCALL ResetTrackZoneVisits(TrackPathManager* manager) {
    manager->ResetZoneVisits();
}
unsigned NFS_THISCALL EnableTrackBarriers(TrackPathManager* manager, const char* name) {
    return manager->EnableBarriers(name);
}
} // namespace nfs::world

NFS_BIND_CODE(0x00722A70, nfs::world::ResetTrackPathManager);
NFS_DIAGNOSTIC_CODE(0x00722A70, nfs::world::ResetTrackPathManager);
NFS_BIND_CODE(0x00722AB0, nfs::world::UnloadTrackPathChunk);
NFS_DIAGNOSTIC_CODE(0x00722AB0, nfs::world::UnloadTrackPathChunk);
NFS_BIND_CODE(0x00722B30, nfs::world::ClearTrackBarrierFlags);
NFS_DIAGNOSTIC_CODE(0x00722B30, nfs::world::ClearTrackBarrierFlags);
NFS_BIND_CODE(0x00722DB0, nfs::world::RebuildTrackPathGroups);
NFS_DIAGNOSTIC_CODE(0x00722DB0, nfs::world::RebuildTrackPathGroups);
NFS_BIND_CODE(0x00722E10, nfs::world::ResetTrackZoneVisits);
NFS_DIAGNOSTIC_CODE(0x00722E10, nfs::world::ResetTrackZoneVisits);
NFS_BIND_CODE(0x007273C0, nfs::world::LoadTrackPathChunk);
NFS_DIAGNOSTIC_CODE(0x007273C0, nfs::world::LoadTrackPathChunk);
NFS_BIND_CODE(0x0072BA80, nfs::world::EnableTrackBarriers);
NFS_DIAGNOSTIC_CODE(0x0072BA80, nfs::world::EnableTrackBarriers);
