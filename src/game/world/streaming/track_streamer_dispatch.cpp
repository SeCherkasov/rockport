#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/streaming/track_streamer_dispatch.h"
#include "game/world/streaming/track_streamer_read_requests.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/async/queued_file_service.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) PendingSection {
    unsigned char unk_00[0x0c];
    int state;
    unsigned char unk_10[0x38];
    int loadPriority;
    void* destination;
    TrackDiscBundle* bundle;
};
struct __attribute__((may_alias)) BundleSection {
    unsigned keyAndFlags;
    PendingSection* section;
};
static_assert(offsetof(PendingSection, state) == 0x0c);
static_assert(offsetof(PendingSection, loadPriority) == 0x48);
static_assert(offsetof(PendingSection, destination) == 0x4c);
static_assert(offsetof(PendingSection, bundle) == 0x50);
static_assert(sizeof(BundleSection) == 8);
volatile BundleSection* BundleEntries(TrackDiscBundle& bundle) {
    return reinterpret_cast<volatile BundleSection*>(
        reinterpret_cast<unsigned char*>(&bundle) + sizeof(TrackDiscBundle));
}
void CompleteDiscBundleRead(void* context) {
    auto* const owner = &::nfs::world::TrackStreamer::Current();
    owner->CompleteDiscBundle(static_cast<TrackDiscBundle*>(context));
}
void CompleteQueuedDiscBundleRead(void* context, int) {
    CompleteDiscBundleRead(context);
}

class SectionLoadQueue {
public:
    explicit SectionLoadQueue(TrackStreamer& owner) : owner_(owner) {}
    bool HasCapacity() const {
        return __builtin_bit_cast(int, Observed().field_20) < 2;
    }
    void BeginRequest() {
        auto& observed = Observed();
        const unsigned active = observed.field_20;
        observed.field_20 = active + 1u;
    }
    PendingSection* SelectNext() {
        PendingSection* best = nullptr;
        int bestPriority = 0x7fffffff;
        for (int index = 0; index < Observed().field_2c0; ++index) {
            auto* const item = static_cast<PendingSection*>(Observed().field_2c4[index]);
            volatile PendingSection& section = *item;
            const int state = section.state;
            if (state == 1) {
                TrackDiscBundle* const bundle = section.bundle;
                int priority = section.loadPriority;
                if (bundle != nullptr) priority = -1;
                if (priority < bestPriority) {
                    bestPriority = priority;
                    best = item;
                }
            } else if (state == 3) {
                // Native activates against the global streamer, even for a
                // queue entered through a different receiver. Count stays fresh.
                ActivateTrackSection(
                    &::nfs::world::TrackStreamer::Current(),
                    reinterpret_cast<TrackStreamerSectionPrefix*>(item));
            }
        }
        return best;
    }
    const char* FileName() const { return &owner_.field_70; }
private:
    volatile TrackStreamer& Observed() const { return owner_; }
    TrackStreamer& owner_;
};
} // namespace

unsigned TrackStreamer::LoadDiscBundle(TrackDiscBundle* bundle) {
    // Native EDX holds the original bundle across state writes that can alias
    // its incoming pointer cell. All entry paths capture that value first.
    __asm__ volatile("" : "+r"(bundle) : : "memory");
    volatile TrackDiscBundle& observed = *bundle;
    void* destination = nullptr;
    volatile BundleSection* const entries = BundleEntries(*bundle);
    for (int index = 0; index < observed.sectionCount; ++index) {
        PendingSection* const item = entries[index].section;
        if (index == 0) destination = static_cast<volatile PendingSection*>(item)->destination;
        static_cast<volatile PendingSection*>(item)->state = 2;
    }
    SectionLoadQueue queue(*this);
    queue.BeginRequest();
    // Native reads length before offset, after incrementing the active count.
    const unsigned bytes = observed.byteCount;
    const unsigned offset = observed.fileOffset;
    return file::QueuedFileService::QueueWithCallbacks(destination, queue.FileName(),
        offset, bytes, {&CompleteDiscBundleRead, &CompleteQueuedDiscBundleRead}, bundle, nullptr);
}
void TrackStreamer::StartLoadingSections() {
    SectionLoadQueue queue(*this);
    bool found = true;
    while (queue.HasCapacity()) {
        if (!found) break;
        PendingSection* const next = queue.SelectNext();
        if (next == nullptr) {
            found = false;
            continue;
        }
        // A prior activation callback may have changed the selected section.
        TrackDiscBundle* const bundle = static_cast<volatile PendingSection*>(next)->bundle;
        if (bundle != nullptr) LoadDiscBundle(bundle);
        else SubmitTrackSectionRead(this, next);
    }
}
unsigned NFS_THISCALL LoadTrackDiscBundle(TrackStreamer* owner, TrackDiscBundle* bundle) {
    return owner->LoadDiscBundle(bundle);
}
void NFS_THISCALL StartTrackSectionLoads(TrackStreamer* owner) {
    owner->StartLoadingSections();
}
} // namespace nfs::world
NFS_BIND_CODE(0x0072e890, nfs::world::LoadTrackDiscBundle);
NFS_DIAGNOSTIC_CODE(0x0072e890, nfs::world::LoadTrackDiscBundle);
NFS_BIND_CODE(0x0072e8f0, nfs::world::StartTrackSectionLoads);
NFS_DIAGNOSTIC_CODE(0x0072e8f0, nfs::world::StartTrackSectionLoads);
