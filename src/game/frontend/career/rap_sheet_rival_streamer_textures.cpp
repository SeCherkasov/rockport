#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/career/rap_sheet_rival_streamer_detail.h"
#include "game/file/archives/stream_pack_entry_residency.h"

namespace nfs::frontend {
using namespace rival_streamer_detail;

int RapSheetRivalStreamer::CalculateTextures(unsigned* output, int index) {
    auto& fields = Fields(this);
    auto* const keys = reinterpret_cast<volatile unsigned*>(output);
    int count = 0;
    if (fields.portrait != nullptr) {
        const unsigned format = fields.inRace != 0 ? NFS_AT(rdata_0089B1DC)
                                                  : NFS_AT(rdata_0089B1D0);
        keys[0] = str::HashFormatted(reinterpret_cast<const char*>(format), index);
        count = 1;
    }
    if (fields.description != nullptr) {
        const unsigned format = fields.inRace != 0 ? NFS_AT(rdata_0089B1BC)
                                                  : NFS_AT(rdata_0089B1AC);
        keys[count] = str::HashFormatted(reinterpret_cast<const char*>(format), index);
        ++count;
    }
    if (fields.extra != nullptr) {
        const unsigned format = fields.inRace != 0 ? NFS_AT(rdata_0089B198)
                                                  : NFS_AT(rdata_0089B188);
        keys[count] = str::HashFormatted(reinterpret_cast<const char*>(format), index);
        ++count;
    }
    return count;
}

void RapSheetRivalStreamer::LoadTextures() {
    auto& fields = Fields(this);
    const unsigned loaded = fields.pendingIndex;
    if (loaded == fields.rivalIndex) return;
    const int count = fields.pendingRequests;
    if (count != 0) {
        file::StreamPackEntryResidency::ReleaseTextureReferences(textureKeys, count);
        fields.pendingRequests = 0;
        fields.pendingIndex = 0xffffffffu;
    }
    const unsigned index = fields.rivalIndex;
    SubmitTextures(this, __builtin_bit_cast(int, index));
}

void RapSheetRivalStreamer::NotifyWidget(unsigned message) {
    const char* const package = static_cast<const char*>(Fields(this).owner);
    void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(message), package, -4,
        0xff);
}

void RapSheetRivalStreamer::PublishTexture(void* widget, unsigned texture, bool holdFlags) {
    if (widget == nullptr || At<unsigned>(widget, 0x24) == texture) return;
    if (holdFlags) {
        const unsigned flags = At<unsigned>(widget, 0x1c) | 0x02400000u;
        At<unsigned>(widget, 0x24) = texture;
        At<unsigned>(widget, 0x1c) = flags;
    } else {
        At<unsigned>(widget, 0x24) = texture;
        At<unsigned>(widget, 0x1c) |= 0x02400000u;
    }
}

void RapSheetRivalStreamer::CompleteTextures() {
    auto& fields = Fields(this);
    const unsigned pending = fields.pendingIndex;
    const bool changed = pending != fields.rivalIndex;
    fields.busy = 0;
    if (changed) {
        LoadTextures();
        return;
    }
    unsigned taken = 0;
    if (fields.portrait != nullptr) {
        NotifyWidget(0xc0942e85u);
        const unsigned first = fields.textureKeys[0];
        CodeAt<void*(unsigned, int, int)>(0x00503400u)(first, 0, 0);
        void* const widget = fields.portrait;
        const unsigned texture = fields.textureKeys[0];
        PublishTexture(widget, texture, false);
        taken = 1;
        ClearSubtree(fields.portrait);
    }
    if (fields.description != nullptr) {
        NotifyWidget(0x8c9d4547u);
        void* const widget = fields.description;
        const unsigned texture = fields.textureKeys[taken];
        PublishTexture(widget, texture, false);
        ++taken;
        ClearSubtree(fields.description);
    }
    if (fields.extra != nullptr) {
        NotifyWidget(0xd22b95d0u);
        void* const widget = fields.extra;
        const unsigned texture = fields.textureKeys[taken];
        PublishTexture(widget, texture, true);
        ClearSubtree(fields.extra);
    }
}
}  // namespace nfs::frontend
