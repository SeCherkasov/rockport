#include "game/frontend/career/rap_sheet_rival_streamer_detail.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/streamed_texture_bindings.h"

namespace nfs::frontend::rival_streamer_detail {

void ReserveMemory(RapSheetRivalStreamer* reader) {
    auto* const reserve = CodeAt<ReserveFn>(0x00731040u);
    Fields(reader).state = 7;
    void* const streamer = WorldStreamer();
    RaceReservation() = 1;
    reserve(streamer, 0x180000u, RapSheetRivalStreamer::MemoryReady, reader);
}

void OpenPack(RapSheetRivalStreamer* reader) {
    const char* const name = PackName();
    Fields(reader).memoryReady = 1;
    file::StreamPackLifetime::AcquireTexture(name, RapSheetRivalStreamer::PackReady,
                                            reader, 0);
}

void ReleasePack(RapSheetRivalStreamer* reader) {
    const char* const name = PackName();
    file::StreamedTextureBindings::WaitForPack(name);
    const int count = Fields(reader).pendingRequests;
    unsigned* const keys = reader->textureKeys;
    file::StreamPackEntryResidency::ReleaseTextureReferences(keys, count);
    Fields(reader).pendingRequests = 0;
    Fields(reader).pendingIndex = 0xffffffffu;
    file::StreamPackLifetime::ReleaseTexture(name);
}

unsigned BindWidgets(RapSheetRivalStreamer* reader, unsigned index, void* portrait,
                     void* description, void* extra) {
    auto& fields = Fields(reader);
    fields.rivalIndex = index;
    fields.portrait = portrait;
    fields.description = description;
    fields.extra = extra;
    MarkSubtree(portrait);
    void* const currentDescription = fields.description;
    MarkSubtree(currentDescription);
    void* const currentExtra = fields.extra;
    MarkSubtree(currentExtra);
    return fields.busy;
}

void SubmitTextures(RapSheetRivalStreamer* reader, int index) {
    unsigned* const keys = reader->textureKeys;
    auto& fields = Fields(reader);
    fields.busy = 1;
    fields.pendingIndex = __builtin_bit_cast(unsigned, index);
    const int count = reader->CalculateTextures(keys, index);
    const unsigned state = fields.state;
    fields.pendingRequests = count;
    file::StreamEntryRequests::LoadTextures(keys, count, RapSheetRivalStreamer::TextureReady,
                                          reader, __builtin_bit_cast(int, state));
}

}  // namespace nfs::frontend::rival_streamer_detail
