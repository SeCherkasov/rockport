#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/frontend/career/rap_sheet_rival_streamer_detail.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/stream_pack_lifetime.h"

namespace nfs::frontend {
using namespace rival_streamer_detail;

RapSheetRivalStreamer* RapSheetRivalStreamer::Initialize(void* package,
                                                        unsigned char racing) {
    auto& fields = Fields(this);
    fields.owner = package;
    fields.rivalIndex = 0xffffffffu;
    fields.pendingIndex = 0xffffffffu;
    fields.table = NFS_AT(rdata_0089C3F8);
    fields.state = 0;
    fields.inRace = racing;
    fields.busy = 1;
    fields.memoryReady = 0;
    fields.pendingRequests = 0;
    fields.portrait = nullptr;
    fields.description = nullptr;
    fields.extra = nullptr;
    if (racing != 0) ReserveMemory(this);
    else file::StreamPackLifetime::AcquireTexture(PackName(), PackReady, this, 0);
    return this;
}

void RapSheetRivalStreamer::Destroy() {
    auto& fields = Fields(this);
    const unsigned char racing = fields.inRace;
    fields.table = NFS_AT(rdata_0089C3F8);
    if (racing != 0) {
        if (fields.memoryReady == 0) ::nfs::world::WaitForTrackLoading(static_cast<::nfs::world::TrackStreamer*>(WorldStreamer()));
        RaceReservation() = 0;
        world::RefreshTrackLoading(WorldStreamer());
    }
    ReleasePack(this);
}

RapSheetRivalStreamer* RapSheetRivalStreamer::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

void RapSheetRivalStreamer::SetRival(unsigned index, void* portraitWidget,
                                    void* descriptionWidget, void* extraWidget) {
    if (BindWidgets(this, index, portraitWidget, descriptionWidget, extraWidget) == 0)
        LoadTextures();
}
void RapSheetRivalStreamer::ReloadTextures() {
    Fields(this).busy = 0;
    LoadTextures();
}
void RapSheetRivalStreamer::PackReady(void* reader) {
    static_cast<RapSheetRivalStreamer*>(reader)->ReloadTextures();
}
void RapSheetRivalStreamer::MemoryReady(void* reader) {
    OpenPack(static_cast<RapSheetRivalStreamer*>(reader));
}
void RapSheetRivalStreamer::TextureReady(void* reader) {
    static_cast<RapSheetRivalStreamer*>(reader)->CompleteTextures();
}
}  // namespace nfs::frontend
