#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/career/rap_sheet_milestones_detail.h"

namespace nfs::math {
template<unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void*, const float*);
}
namespace nfs::frontend {
using namespace milestones_detail;
void* RapSheetMilestonesScreen::FindWidget(unsigned key) {
    const char* const package = static_cast<volatile RapSheetMilestonesScreen*>(this)->base.packageName;
    if (package == nullptr) return nullptr;
    void* const screen = LookupName(Engine(), package);
    if (screen == nullptr) return nullptr;
    return FindByMatcher(screen, Pointer(key));
}
void RapSheetMilestonesScreen::PreviewSelection() {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    if (fields.milestones.selected == nullptr) return;
    float turn = 0.0f;
    float scale[2];
    float size[2];
    void* const map = fields.map;
    if (map != nullptr) {
        ::nfs::frontend::UITrackMapStreamer::Attach(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(map),
            nullptr,
            fields.mapWidget,
            nullptr,
            nullptr);
        void* const fresh = fields.map;
        void* const frame = Field(fresh, 0x1c);
        At<unsigned char>(fresh, 0xcc) = 0;
        scale[0] = 1.0f;
        scale[1] = 1.0f;
        math::PublishPairFrom<8, 0, 0x34, 0x2c>(frame, scale);
        At<unsigned>(frame, 0) = At<unsigned>(frame, 8);
        At<unsigned>(frame, 4) = At<unsigned>(frame, 0xc);
        At<unsigned short>(frame, 0x28) = 0;
        At<unsigned>(frame, 0x2c) = At<unsigned>(frame, 0x34);
        At<unsigned>(frame, 0x30) = At<unsigned>(frame, 0x38);
        At<unsigned short>(frame, 0x54) = 0;
    }
    auto* const selected = static_cast<MilestoneRow*>(fields.milestones.selected);
    unsigned key;
    if (selected->Kind() == MilestoneRowKind::Milestone)
        key = race::ReadWord_5e5640(At<void*>(fields.milestones.selected, 0x18));
    else
        key = race::ReadWord_5e5810(At<void*>(fields.milestones.selected, 0x1c));
    race::ReadViewPlaceAndHeading_5e44d0(World(), key, size, &turn);
    if (fields.map != nullptr) {
        math::PublishPairFrom<8, 0, 0x34, 0x2c>(Field(fields.map, 0x74), size);
        void* const frame = Field(fields.map, 0x1c);
        scale[0] = 0.27f;
        scale[1] = 0.27f;
        math::PublishPairFrom<8, 0, 0x34, 0x2c>(frame, scale);
    }
    PublishTurn_514e20(FindWidget(0xaf51dd73u), turn);
}
}  // namespace nfs::frontend
