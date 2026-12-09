#include "game/world/streaming/track_streamer_loading_lifetime.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/file/archives/resource_file.h"
#include "game/file/async/deferred_callback_queue.h"
#include "game/render/scene/sky_environment.h"
#include "core/hook.h"

#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) LoadingLifetimeFields {
    TrackStreamerSectionPrefix* sections;
    int sectionCount;
    unsigned char unk08[0x18];
    unsigned activeReads;
    unsigned char unk24[0xcc];
    unsigned primaryChangeClockBits;
    unsigned char unkf4[0x60];
    unsigned secondaryChangeClockBits;
    unsigned char unk158[0x30];
    unsigned phase;
    unsigned char unk18c[6];
    unsigned char completionPending;
    unsigned char boundaryChanged;
    unsigned char unk194[0x6c4];
    void* completion;
    void* completionArgument;
};
static_assert(offsetof(LoadingLifetimeFields, activeReads) == 0x20);
static_assert(offsetof(LoadingLifetimeFields, primaryChangeClockBits) == 0xf0);
static_assert(offsetof(LoadingLifetimeFields, secondaryChangeClockBits) == 0x154);
static_assert(offsetof(LoadingLifetimeFields, phase) == 0x188);
static_assert(offsetof(LoadingLifetimeFields, completionPending) == 0x192);
static_assert(offsetof(LoadingLifetimeFields, boundaryChanged) == 0x193);
static_assert(offsetof(LoadingLifetimeFields, completion) == 0x858);
static_assert(offsetof(LoadingLifetimeFields, completionArgument) == 0x85c);

volatile LoadingLifetimeFields& Fields(TrackStreamer& owner) {
    return *reinterpret_cast<volatile LoadingLifetimeFields*>(&owner);
}
TrackStreamer* Hold(TrackStreamer& owner) {
    auto* held = &owner;
    __asm__ volatile("" : "+r"(held) : : "memory");
    return held;
}
} // namespace

void TrackStreamerLoadingLifetime::WaitForReads(TrackStreamer& owner) {
    auto* held = Hold(owner);
    while (Fields(*held).activeReads != 0)
        file::ResourceLoading::Service();
}

void TrackStreamerLoadingLifetime::QueueCompletion(TrackStreamer& owner) {
    auto* held = Hold(owner);
    auto& fields = Fields(*held);
    void* callback = fields.completion;
    if (!callback) return;
    void* argument = fields.completionArgument;
    // Queueing precedes the clears; the queue owner may observe the live pair.
    __asm__ volatile("" : "+r"(callback), "+r"(argument) : : "memory");
    file::DeferredFileCallbackQueue::Enqueue(
        reinterpret_cast<file::DeferredFileCallback*>(callback),
        reinterpret_cast<unsigned>(argument));
    fields.completion = nullptr;
    fields.completionArgument = nullptr;
}

void TrackStreamerLoadingLifetime::Complete() {
    auto* owner = Hold(owner_);
    auto& fields = Fields(*owner);
    fields.phase = 0;
    fields.completionPending = 0;
    fields.boundaryChanged = 0;
    render::SkyEnvironment::LoadTrackModel();
    fields.primaryChangeClockBits = 0;
    fields.secondaryChangeClockBits = 0;
    QueueCompletion(*owner);
}

void TrackStreamerLoadingLifetime::ReleaseLoadedSections(TrackStreamer& owner) {
    auto* held = Hold(owner);
    auto& fields = Fields(*held);
    int count = fields.sectionCount;
    unsigned offset = 0;
    int index = 0;
    while (index < count) {
        // A release can change both the table base and count.
        auto* section = reinterpret_cast<TrackStreamerSectionPrefix*>(
            reinterpret_cast<unsigned char*>(fields.sections) + offset);
        const unsigned state =
            reinterpret_cast<volatile TrackStreamerSectionPrefix*>(section)->state;
        if (state == 3 || state == 4)
            ReleaseTrackSection(held, section);
        count = fields.sectionCount;
        ++index;
        offset += 0x5cu;
    }
}

void TrackStreamerLoadingLifetime::Shutdown() {
    auto* owner = Hold(owner_);
    WaitForReads(*owner);
    ReleaseLoadedSections(*owner);
    ReleaseReservedTrackSections(owner);
    ClearTrackCurrentZones(owner);
}

void TrackStreamerLoadingLifetime::UnloadOne(volatile unsigned& actualIdentifier) {
    auto* owner = Hold(owner_);
    WaitForReads(*owner);
    auto& fields = Fields(*owner);
    const int count = fields.sectionCount;
    if (count > 0) {
        auto* section = fields.sections;
        // Native captures the original key only after the wait, count and base;
        // its subsequent scan compares the low WORD and stops at the first hit.
        const unsigned identifier = actualIdentifier;
        for (int index = 0; index < count; ++index) {
            if (reinterpret_cast<volatile TrackStreamerSectionPrefix*>(section)->identifier ==
                static_cast<short>(identifier)) {
                ReleaseTrackSection(owner, section);
                break;
            }
            section = reinterpret_cast<TrackStreamerSectionPrefix*>(
                reinterpret_cast<unsigned char*>(section) + 0x5cu);
        }
    }
    ClearTrackCurrentZones(owner);
}

void NFS_THISCALL CompleteTrackStreaming(TrackStreamer* owner) {
    TrackStreamerLoadingLifetime(*owner).Complete();
}
void NFS_THISCALL ShutdownTrackStreaming(TrackStreamer* owner) {
    TrackStreamerLoadingLifetime(*owner).Shutdown();
}
__attribute__((noipa)) void TrackStreamerLoadingLifetime::UnloadIncoming(
    TrackStreamer* owner, volatile unsigned* actualIdentifier) {
    TrackStreamerLoadingLifetime(*owner).UnloadOne(*actualIdentifier);
}
__attribute__((naked)) void NFS_THISCALL UnloadTrackStreamingSection(
    TrackStreamer*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $4"
        : : [run] "i"(&TrackStreamerLoadingLifetime::UnloadIncoming) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x007286d0, nfs::world::CompleteTrackStreaming);
NFS_DIAGNOSTIC_CODE(0x007286d0, nfs::world::CompleteTrackStreaming);
NFS_BIND_CODE(0x00728730, nfs::world::ShutdownTrackStreaming);
NFS_DIAGNOSTIC_CODE(0x00728730, nfs::world::ShutdownTrackStreaming);
NFS_BIND_CODE(0x00728790, nfs::world::UnloadTrackStreamingSection);
NFS_DIAGNOSTIC_CODE(0x00728790, nfs::world::UnloadTrackStreamingSection);
