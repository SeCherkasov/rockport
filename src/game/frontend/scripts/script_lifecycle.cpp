#include "game/array/element_lifetime.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/script_events.h"
#include "game/frontend/scripts/script_lifetime_internal.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

#include <bit>

namespace nfs::frontend {
namespace script_lifetime {
namespace {
void ReleaseEvents(void* payload) {
    auto& credits = *static_cast<Credits*>(payload);
    FEEventArray::Release(&credits.script->EventStorage());
}
}

void ReleaseCredits(void* payload) {
    auto& credits = *static_cast<Credits*>(payload);
    if (credits.stage == 1) {
        credits.stage = 0;
        platform::RunWithRuntimeCleanup(ReleaseEvents, ReleaseCredits, &credits);
    } else if (credits.stage == 0) {
        credits.stage = -1;
        At<unsigned>(credits.script, 0) = NFS_AT(rdata_008A2C14);
    }
}

void InitializePrefix(FEScript* script) {
    At<unsigned>(script, 4) = 0xabadcafeu;
    At<unsigned>(script, 8) = 0xabadcafeu;
    At<unsigned>(script, 0) = NFS_AT(rdata_008A2CA4, 0x48);
}

void InitializeTail(FEScript* script) {
    At<unsigned>(script, 0x2c) = 0;
    At<unsigned>(script, 0x30) = 0;
    At<unsigned>(script, 0xc) = 0;
    At<unsigned>(script, 0x14) = 0;
    At<unsigned>(script, 0x18) = 0;
    At<unsigned>(script, 0x1c) = 0;
    At<unsigned>(script, 0x20) = 0;
}

namespace {
void DestroyTracks(void* tracks) {
    const int count = At<int>(tracks, -4u);
    void* const block = Offset(tracks, -4u);
    ::nfs::array::DestroyElements(
        tracks, 0x38, count,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(FEKeyTrack::Destroy));
    memory::runtime::Release(block);
}

void DestroyBody(void* payload) {
    auto& credits = *static_cast<Credits*>(payload);
    FEScript* const script = credits.script;
    At<unsigned>(script, 0) = NFS_AT(rdata_008A2CA4, 0x48);
    void* const tracks = At<void*>(script, 0x20);
    credits.stage = 1;
    if (tracks != nullptr) {
        DestroyTracks(tracks);
    }
    void* const name = At<void*>(script, 0x2c);
    At<void*>(script, 0x20) = nullptr;
    if (name != nullptr) {
        memory::runtime::Release(name);
    }
    At<void*>(script, 0x2c) = nullptr;
    memory::runtime::Release(At<void*>(script, 0x28));
    At<void*>(script, 0x28) = nullptr;
    At<unsigned>(script, 0) = NFS_AT(rdata_008A2C14);
    credits.stage = -1;
}

struct TrackAllocation {
    FEScript* script;
    volatile unsigned* incoming;
    bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& allocation = *static_cast<TrackAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        memory::runtime::Release(reinterpret_cast<void*>(*allocation.incoming));
    }
}

void ReplaceTracks(void* payload) {
    auto& allocation = *static_cast<TrackAllocation*>(payload);
    FEScript* const script = allocation.script;
    void* const old = At<void*>(script, 0x20);
    if (old != nullptr) {
        DestroyTracks(old);
    }
    // 5BF270: read the actual count only after the old array callbacks/free.
    const unsigned count = *allocation.incoming;
    At<void*>(script, 0x20) = nullptr;
    At<unsigned>(script, 0x1c) = count;
    if (count == 0) {
        return;
    }
    void* const raw = memory::runtime::Allocate(count * 0x38u + 4u);
    *allocation.incoming = reinterpret_cast<unsigned>(raw);
    allocation.armed = true;
    void* tracks = nullptr;
    if (raw != nullptr) {
        tracks = Offset(raw, 4);
        At<unsigned>(raw, 0) = count;
        ::nfs::array::ConstructElements(
            tracks, 0x38, std::bit_cast<int>(count),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(FEKeyTrack::Initialize),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(FEKeyTrack::Destroy));
    }
    At<void*>(script, 0x20) = tracks;
    allocation.armed = false;
}
}  // namespace
}  // namespace script_lifetime

FEScript* NFS_THISCALL FEScript::Initialize(FEScript* script) {
    script_lifetime::InitializePrefix(script);
    script_lifetime::At<unsigned>(script, 0x24) = 0;
    script_lifetime::At<unsigned>(script, 0x28) = 0;
    script_lifetime::InitializeTail(script);
    return script;
}

void NFS_THISCALL FEScript::Destroy(FEScript* script) {
    script_lifetime::Credits credits{script};
    platform::RunWithRuntimeCleanup(script_lifetime::DestroyBody,
                                    script_lifetime::ReleaseCredits, &credits);
}

void FEScript::SetTrackCountBorrowed(volatile unsigned& incoming) {
    script_lifetime::TrackAllocation allocation{this, &incoming};
    platform::RunWithRuntimeCleanup(script_lifetime::ReplaceTracks,
                                    script_lifetime::ReleaseAllocation, &allocation);
}
}  // namespace nfs::frontend
