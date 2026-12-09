#include "game/world/streaming/track_streamer_read_requests.h"

#include "core/hook.h"
#include "game/file/archives/chunk_loader.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/bfile_system.h"
#include "game/memory/allocation/heap.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) SectionRead {
    unsigned char unk_00[0x0c];
    unsigned state;
    unsigned fileSlot;
    unsigned fileOffset;
    unsigned expandedBytes;
    unsigned storedBytes;
    unsigned char unk_20[0x2c];
    void* destination;
};
static_assert(offsetof(SectionRead, fileOffset) == 0x14);
static_assert(offsetof(SectionRead, destination) == 0x4c);

// Preserve the native low-byte store at +8; the remaining padding retains
// the prior boundary's unspecified contents, rather than a new DWORD value.
void SetDeferredByte(file::QueuedFileOptions& options, unsigned char value) {
    reinterpret_cast<volatile unsigned char*>(&options.deferredCompletion)[0] = value;
}
void CompleteSectionRead(void* context) {
    auto* const owner = &::nfs::world::TrackStreamer::Current();
    owner->SectionLoaded(*static_cast<TrackStreamerSectionPrefix*>(context));
}
void CompleteQueuedSectionRead(void* context, int) {
    CompleteSectionRead(context);
}
[[gnu::noipa]] void SubmitIncoming(TrackStreamer* owner, void* volatile* actualSection) {
    TrackStreamerReadRequests(*owner).SubmitSection(*actualSection);
}
}  // namespace

unsigned TrackStreamerReadRequests::BeginFile(const char* path) {
    TrackStreamer* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TrackStreamer&>(*heldOwner);
    const char* const existing = fields.field_b4;
    if (existing != nullptr) return reinterpret_cast<unsigned>(existing);

    // The original captures the path before publishing either of these fields.
    __asm__ volatile("" : "+r"(path) : : "memory");
    fields.field_b1 = 1;
    fields.field_b4 = path;
    const int measured = file::GetSize(path);
    if (measured < 0) {
        // Retain the accepted failed-size refusal boundary.
        fields.field_b1 = 0;
        fields.field_b4 = nullptr;
        fields.field_b8 = nullptr;
        fields.field_bc = 0;
        return 0;
    }
    fields.field_bc = static_cast<unsigned>(measured);
    void* const destination = memory::HeapAlloc(static_cast<unsigned>(measured), 0x2047u);
    const unsigned bytes = fields.field_bc;
    const char* const name = fields.field_b4;
    fields.field_b8 = destination;
    if (destination == nullptr) {
        // Existing port policy: native forwards null and keeps busy set.
        // Preserve the already accepted refusal, rather than broadening it here.
        fields.field_b1 = 0;
        fields.field_b4 = nullptr;
        fields.field_bc = 0;
        return 0;
    }
    file::QueuedFileOptions options;
    SetDeferredByte(options, 0);
    options.unk_0c = 0;
    options.priority = 0;
    options.maxReadBytes = 0x400000;
    return file::QueuedFileService::QueueCompatibility(destination, name, 0, bytes,
        CodeAddress(0x0072bb00u), heldOwner, &options);
}

unsigned TrackStreamerReadRequests::CompleteFile() {
    TrackStreamer* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TrackStreamer&>(*heldOwner);
    const char* const name = fields.field_b4;
    const unsigned bytes = fields.field_bc;
    void* const destination = fields.field_b8;
    const unsigned reply =
        file::ChunkRun::LoadFromNativeRequest(destination, bytes, name);
    fields.field_b1 = 0;
    return reply;
}

void TrackStreamerReadRequests::SubmitSection(void* volatile& actualSection) {
    TrackStreamer* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TrackStreamer&>(*heldOwner);
    fields.field_20 = fields.field_20 + 1u;
    // Counter publication may alias the original request-pointer formal.
    void* section = actualSection;
    __asm__ volatile("" : "+r"(section) : : "memory");
    auto& request = *static_cast<volatile SectionRead*>(section);
    const unsigned expanded = request.expandedBytes;
    const unsigned stored = request.storedBytes;
    request.state = 2;

    file::QueuedFileOptions options;
    const file::QueuedFileOptions* selected = nullptr;
    if (stored != expanded) {
        options.priority = *reinterpret_cast<volatile unsigned*>(NFS_AT(defaultStreamingPriority));
        options.unk_0c = expanded;
        selected = &options;
    }
    const unsigned offset = request.fileOffset;
    const unsigned slot = request.fileSlot;
    const unsigned nameAddress = reinterpret_cast<unsigned>(heldOwner) + (slot << 6) + 0x30u;
    void* const destination = request.destination;
    if (selected != nullptr) {
        options.maxReadBytes = 0x07ffffff;
        SetDeferredByte(options, 1);
    }
    file::QueuedFileService::QueueWithCallbacks(destination,
        reinterpret_cast<const char*>(nameAddress), offset, stored,
        {&CompleteSectionRead, &CompleteQueuedSectionRead}, section, selected);
}

unsigned NFS_THISCALL BeginTrackFileRead(TrackStreamer* owner, const char* path) {
    return TrackStreamerReadRequests(*owner).BeginFile(path);
}
unsigned CompleteTrackFileRead(TrackStreamer* owner) {
    return TrackStreamerReadRequests(*owner).CompleteFile();
}
// Native reads S+4 only after the active-read counter has been published.
__attribute__((naked)) void NFS_THISCALL SubmitTrackSectionRead(TrackStreamer*, void*) {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %P[submit]\n\t"
        "addl $8,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\t"
        "ret $4\n\t"
        : : [submit] "i" (&SubmitIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0072c220, nfs::world::BeginTrackFileRead);
NFS_DIAGNOSTIC_CODE(0x0072c220, nfs::world::BeginTrackFileRead);
NFS_BIND_CODE(0x0072bb00, nfs::world::CompleteTrackFileRead);
NFS_DIAGNOSTIC_CODE(0x0072bb00, nfs::world::CompleteTrackFileRead);
NFS_BIND_CODE(0x0072dac0, nfs::world::SubmitTrackSectionRead);
NFS_DIAGNOSTIC_CODE(0x0072dac0, nfs::world::SubmitTrackSectionRead);
