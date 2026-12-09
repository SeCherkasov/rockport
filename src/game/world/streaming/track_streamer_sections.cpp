#include "game/world/streaming/world_streaming_depth.h"
#include "game/world/streaming/track_streamer_live_regions.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/file/archives/chunk_loader.h"
#include "game/memory/allocation/heap.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::file {
bool Split_658dd0(void** block, unsigned* size, unsigned flags, void* context);
}
namespace nfs::world {
unsigned SetTrackSectionPublicationGate(unsigned gate) {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008F2928)) = gate;
    return gate;
}

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile TrackStreamer& Fields(TrackStreamer& owner) { return owner; }
volatile TrackStreamerSectionPrefix& Fields(TrackStreamerSectionPrefix& section) {
    return section;
}
struct SectionBuffers { void* block; unsigned size; };
static_assert(sizeof(SectionBuffers) == 8);
// The activation gate precedes the native read of the original section cell.
struct __attribute__((may_alias)) ActivationArguments {
    TrackStreamerSectionPrefix* volatile section;
};
class SectionResidency {
public:
    explicit SectionResidency(TrackStreamer& owner) : owner_(owner) {}
    void EnterActivation() {
        auto& owner = Fields(owner_);
        owner.field_24 = __builtin_bit_cast(int,
            static_cast<unsigned>(owner.field_24) + 1u);
        auto& depth = static_cast<volatile unsigned&>(WorldStreamingDepth());
        depth = depth + 1u;
        SetTrackSectionPublicationGate(0u);
    }
    void Activate(TrackStreamerSectionPrefix& section) {
        auto& entry = Fields(section);
        SectionBuffers buffers{entry.data, entry.field_54};
        file::Split_658dd0(&buffers.block, &buffers.size, 0x2087u, &section);
        entry.field_54 = buffers.size;
        entry.data = buffers.block;
        entry.state = 4u;
        entry.field_40 = 0u;
        auto& depth = static_cast<volatile unsigned&>(WorldStreamingDepth());
        depth = depth - 1u;
        SetTrackSectionPublicationGate(1u);
    }
    unsigned Release(TrackStreamerSectionPrefix& section) {
        auto& entry = Fields(section);
        unsigned result = 0;
        if (entry.state == 4u) result = owner_.UnactivateSection(section);
        if (entry.state != 3u) return result;
        void* const held = entry.field_3c;
        if (held != nullptr) {
            void* const current = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
            if (held == current && Fields(owner_).field_2b4 !=
                    reinterpret_cast<unsigned>(current)) {
                Global<unsigned char>(NFS_AT(bss_00915F79)) = 1;
                // Observe the current publication again before clearing the flag.
                void* const fresh = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
                Global<unsigned char>(NFS_AT(bss_00915F79)) = 0;
                Fields(owner_).field_2b4 = reinterpret_cast<unsigned>(fresh);
            }
        }
        // Capture the free argument before the owner publication, as in native.
        void* const data = entry.data;
        entry.field_3c = nullptr;
        memory::HeapFree(data);
        entry.data = nullptr;
        entry.state = 0u;
        entry.field_40 = 0u;
        auto& owner = Fields(owner_);
        result = owner.field_1c - 1u;
        owner.field_1c = result;
        return result;
    }
    void AccountLoaded(TrackStreamerSectionPrefix& section) {
        auto& owner = Fields(owner_);
        auto& entry = Fields(section);
        const unsigned loading = owner.field_20;
        const unsigned loaded = owner.field_1c;
        owner.field_20 = loading - 1u;
        owner.field_1c = loaded + 1u;
        const unsigned char activate = entry.flags;
        entry.field_40 = Global<unsigned>(NFS_AT(realTimeTicks));
        if (activate != 0) {
            auto* pointer = &section;
            owner_.ActivateSection(pointer);
        }
        if ((entry.flags & 1u) != 0) AddCategory(section, false);
        if ((entry.flags & 2u) != 0) AddCategory(section, true);
    }
private:
    void AddCategory(TrackStreamerSectionPrefix& section, bool second) {
        auto& owner = Fields(owner_);
        volatile unsigned& count = second ? owner.field_15c : owner.field_f8;
        volatile unsigned& bytes = second ? owner.field_164 : owner.field_100;
        const unsigned heldCount = count;
        const unsigned heldBytes = bytes;
        count = heldCount + 1u;
        const unsigned sectionBytes = Fields(section).byte_size;
        bytes = heldBytes + sectionBytes;
    }
    TrackStreamer& owner_;
};
}
void TrackStreamer::ActivateSection(TrackStreamerSectionPrefix* volatile& actual) {
    SectionResidency residency(*this);
    residency.EnterActivation();
    TrackStreamerSectionPrefix* const section = actual;
    residency.Activate(*section);
}
unsigned TrackStreamer::ReleaseSection(TrackStreamerSectionPrefix& section) {
    return SectionResidency(*this).Release(section);
}
unsigned TrackStreamer::UnactivateSection(TrackStreamerSectionPrefix& section) {
    auto& entry = Fields(section);
    entry.field_3c = nullptr;
    void* const stamp = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
    Global<unsigned char>(NFS_AT(bss_00915F78)) = 1;
    void* const data = entry.data;
    const unsigned bytes = entry.field_54;
    entry.field_3c = stamp;
    // The accepted ChunkRun contract observes only the first two words.
    file::ChunkRun::Unload(data, bytes);
    Global<unsigned char>(NFS_AT(bss_00915F78)) = 0;
    auto& owner = Fields(*this);
    owner.field_24 = __builtin_bit_cast(int,
        static_cast<unsigned>(owner.field_24) - 1u);
    entry.state = 3u;
    return ReleaseSection(section);
}
void TrackStreamer::SectionLoaded(TrackStreamerSectionPrefix& section) {
    auto* heldSection = &section;
    // Native keeps this pointer across activation callbacks, not the incoming cell.
    asm volatile("" : "+r"(heldSection) : : "memory");
    auto& entry = Fields(*heldSection);
    const unsigned bytes = entry.byte_size;
    entry.field_54 = bytes;
    void* const data = entry.data;
    (void)data;
    entry.state = 3u;
    // Native 658DC0 is an accepted PC no-op; it observes neither packet word.
    SectionResidency(*this).AccountLoaded(*heldSection);
    TrackStreamerLiveRegions(*this).RecalculateWeight();
}
unsigned TrackStreamer::ReleaseOldestSection() {
    const int count = Fields(*this).field_4;
    if (count <= 0) return 0u;
    auto* cursor = Fields(*this).field_0;
    TrackStreamerSectionPrefix* oldest = nullptr;
    for (int left = count; left > 0; --left, cursor += 0x5cu) {
        auto* const section = reinterpret_cast<TrackStreamerSectionPrefix*>(cursor);
        const auto& entry = Fields(*section);
        if (entry.state == 3u && entry.flags == 0u &&
            (oldest == nullptr || entry.stamp < Fields(*oldest).stamp))
            oldest = section;
    }
    if (oldest == nullptr) return 0u;
    ReleaseSection(*oldest);
    return Fields(*oldest).field_54;
}
struct TrackSectionEntries {
    __attribute__((noipa, used)) static void Activate(
            TrackStreamer* owner, ActivationArguments* actual) {
        owner->ActivateSection(actual->section);
    }
};
__attribute__((naked, noinline)) void NFS_THISCALL ActivateTrackSection(
        [[maybe_unused]] TrackStreamer* owner,
        [[maybe_unused]] TrackStreamerSectionPrefix* section) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\tandl $-16,%%esp\n\t"
        "subl $8,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "pushl %%ecx\n\tcall %P[activate]\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa %%esp,4\n\t.cfi_restore %%ebp\n\tret $4"
        : : [activate] "i"(&TrackSectionEntries::Activate) : "memory");
}
unsigned NFS_THISCALL ReleaseTrackSection(TrackStreamer* owner,
        TrackStreamerSectionPrefix* section) { return owner->ReleaseSection(*section); }
void NFS_THISCALL TrackSectionLoaded(TrackStreamer* owner,
        TrackStreamerSectionPrefix* section) { owner->SectionLoaded(*section); }
unsigned NFS_THISCALL ReleaseOldestTrackSection(TrackStreamer* owner) {
    return owner->ReleaseOldestSection();
}
unsigned NFS_THISCALL UnactivateTrackSection(TrackStreamer* owner,
        TrackStreamerSectionPrefix* section) { return owner->UnactivateSection(*section); }
} // namespace nfs::world

NFS_BIND_CODE(0x00727de0, nfs::world::ActivateTrackSection);
NFS_DIAGNOSTIC_CODE(0x00727de0, nfs::world::ActivateTrackSection);
NFS_BIND_CODE(0x00727e60, nfs::world::ReleaseTrackSection);
NFS_DIAGNOSTIC_CODE(0x00727e60, nfs::world::ReleaseTrackSection);
NFS_BIND_CODE(0x00727ee0, nfs::world::TrackSectionLoaded);
NFS_DIAGNOSTIC_CODE(0x00727ee0, nfs::world::TrackSectionLoaded);
NFS_BIND_CODE(0x00727fb0, nfs::world::ReleaseOldestTrackSection);
NFS_DIAGNOSTIC_CODE(0x00727fb0, nfs::world::ReleaseOldestTrackSection);
NFS_BIND_CODE(0x0072c300, nfs::world::UnactivateTrackSection);
NFS_DIAGNOSTIC_CODE(0x0072c300, nfs::world::UnactivateTrackSection);

NFS_BIND_CODE(0x004fcda0, nfs::world::SetTrackSectionPublicationGate);
NFS_DIAGNOSTIC_CODE(0x004fcda0, nfs::world::SetTrackSectionPublicationGate);
