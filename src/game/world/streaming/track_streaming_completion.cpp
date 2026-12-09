#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/streaming/track_streamer_memory_budget.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void* NFS_THISCALL PickBestRecord_72c410(void*);
namespace {
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
using Completion = void(void*);
}

TrackStreamerSectionPrefix* TrackStreamingCompletion::OldestLoaded() const {
    const auto& live = static_cast<volatile TrackStreamer&>(owner_);
    int count = live.field_4;
    if (count <= 0) return nullptr;
    auto* cursor = reinterpret_cast<TrackStreamerSectionPrefix*>(live.field_0);
    TrackStreamerSectionPrefix* oldest = nullptr;
    do {
        const auto& section = static_cast<volatile TrackStreamerSectionPrefix&>(*cursor);
        if (section.state == 3u && section.flags == 0u &&
            (oldest == nullptr || Signed(section.stamp) < Signed(
                static_cast<volatile TrackStreamerSectionPrefix&>(*oldest).stamp)))
            oldest = cursor;
        ++cursor;
    } while (--count != 0);
    return oldest;
}

bool TrackStreamingCompletion::ReleaseOne(volatile TrackSpaceArguments& incoming) {
    auto* oldest = OldestLoaded();
    if (oldest != nullptr) {
        // Hold the selected section through release, then inspect its fresh payload.
        __asm__ volatile("" : "+r"(oldest) : : "memory");
        ReleaseTrackSection(&owner_, oldest);
        if (static_cast<volatile TrackStreamerSectionPrefix&>(*oldest).field_54 != 0u)
            return true;
    }
    if (*reinterpret_cast<volatile unsigned char*>(&incoming.force) == 0u)
        return false;
    auto* victim = static_cast<TrackStreamerSectionPrefix*>(PickBestRecord_72c410(&owner_));
    // Preserve the accepted queue-safety guard around the native nullable result.
    if (!TrackCanJettison(&owner_, victim)) return false;
    JettisonTrackSection(&owner_, victim);
    return true;
}

bool TrackStreamingCompletion::MakeSpace(volatile TrackSpaceArguments& incoming) {
    WaitForTrackLoading(&owner_);
    int freeBytes = Signed(memory::HeapTotalFree(7u));
    // Native captures the first formal only after those two callbacks.
    const int wanted = incoming.bytes;
    while (wanted > freeBytes) {
        if (!ReleaseOne(incoming)) break;
        freeBytes = Signed(memory::HeapTotalFree(7u));
    }
    *reinterpret_cast<volatile int*>(NFS_AT(data_00902140)) = -1;
    return wanted <= Signed(memory::HeapLargestFreeBlock(7u));
}

void TrackStreamingCompletion::Finish() {
    auto& live = static_cast<volatile TrackStreamer&>(owner_);
    const int bytes = Signed(live.field_868);
    MakeTrackStreamingSpace(&owner_, bytes, 1u);
    void* argument = reinterpret_cast<void*>(live.field_864);
    Completion* done = reinterpret_cast<Completion*>(live.field_860);
    // Capture both callback words before publishing the request as complete.
    __asm__ volatile("" : "+r"(argument), "+r"(done) : : "memory");
    live.field_860 = 0u;
    live.field_864 = 0u;
    live.field_868 = 0u;
    done(argument);
}

namespace {
__attribute__((noipa)) bool MakeIncoming(TrackStreamer* owner,
                                       volatile TrackSpaceArguments* incoming) {
    return TrackStreamingCompletion(*owner).MakeSpace(*incoming);
}
}

__attribute__((naked)) bool NFS_THISCALL MakeTrackStreamingSpace(
    TrackStreamer*, int, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[make]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8\n\t"
        : : [make] "i"(&MakeIncoming) : "memory");
}
void NFS_THISCALL FinishTrackStreamingLoad(TrackStreamer* owner) {
    TrackStreamingCompletion(*owner).Finish();
}
} // namespace nfs::world

NFS_BIND_CODE(0x00730bf0, nfs::world::MakeTrackStreamingSpace);
NFS_DIAGNOSTIC_CODE(0x00730bf0, nfs::world::MakeTrackStreamingSpace);
NFS_BIND_CODE(0x00730ca0, nfs::world::FinishTrackStreamingLoad);
NFS_DIAGNOSTIC_CODE(0x00730ca0, nfs::world::FinishTrackStreamingLoad);
