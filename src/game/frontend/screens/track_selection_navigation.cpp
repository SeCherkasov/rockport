#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/screens/track_selection_detail.h"

namespace nfs::frontend {
using namespace track_selection_detail;
void TrackSelectionScreen::StepTrack(int direction) {
    StepTrackIncoming(direction);
}
void TrackSelectionScreen::StepTrackIncoming(const volatile int& direction) {
    if (static_cast<int>(stl::RingPositionOf(&tracks, nullptr)) <= 0)
        return;
    const int step = direction;
    auto* const previousRace = View(this)->selectedRace;
    auto* const head = reinterpret_cast<TrackSelectionRow*>(&tracks);
    if (step == -1 || step == 1) {
        auto* const current = View(this)->selected;
        auto* next = step == -1 ? At<TrackSelectionRow*>(current, 4)
                               : At<TrackSelectionRow*>(current, 0);
        if (next == head)
            next = step == -1 ? View(this)->tracks.last : View(this)->tracks.first;
        View(this)->selected = next;
        View(this)->selectedRace = At<::nfs::race::RaceParameters*>(next, 8);
    }
    auto* const race = View(this)->selectedRace;
    if (race == previousRace)
        return;
    void* const config = Config();
    if ((At<unsigned>(config, 0x12c) & 0x48u) != 0) {
        const unsigned key = race->EventHash();
        At<unsigned>(config, 0x18c) = key;
    }
    PublishMap(this);
    PublishFields();
}
void TrackSelectionScreen::StepRegion(int direction) {
    StepRegionIncoming(direction);
}
void TrackSelectionScreen::StepRegionIncoming(const volatile int& direction) {
    void* const record = RecordAt_56dbe0(Config(), 0xb);
    unsigned char region = At<unsigned char>(record, 0xd);
    const int step = direction; // Actual S+4 is read after RecordAt.
    if (step == -1)
        region = region == 0 ? 3 : static_cast<unsigned char>(region - 1);
    else if (step == 1)
        region = region == 3 ? 0 : static_cast<unsigned char>(region + 1);
    StoreRegion(region);
}
void TrackSelectionScreen::StoreRegion(unsigned char region) {
    void* const freshRecord = RecordAt_56dbe0(Config(), 0xb);
    At<unsigned char>(freshRecord, 0xd) = region;
    RebuildTracks();
    PublishFields();
}
unsigned char TrackSelectionScreen::HandleMouseWheel() {
    float x;
    float y;
    FrontendCursor::ReadPosition(&x, &y);
    void* const trackField = SelectByName(Screen(this), reinterpret_cast<const void*>(0x82cf6fadu));
    if (PointInBounds_54e760(x, y, trackField)) {
        float wheel;
        FrontendCursor::ReadWheel(&wheel);
        if (wheel < Global<float>(NFS_AT(sharedFloatZero))) {
            const char* const package = Screen(this);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x039feffdu, package, 0);
            StepTrack(1);
        } else if (wheel > Global<float>(NFS_AT(sharedFloatZero))) {
            const char* const package = Screen(this);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x0018c32au, package, 0);
            StepTrack(-1);
        }
        return 1;
    }
    void* const regionField = SelectByName(Screen(this), reinterpret_cast<const void*>(0x2c077a9cu));
    if (!PointInBounds_54e760(x, y, regionField))
        return 0;
    float wheel;
    FrontendCursor::ReadWheel(&wheel);
    if (wheel < Global<float>(NFS_AT(sharedFloatZero))) {
        SelectChildByKey_524920(Screen(this), reinterpret_cast<const void*>(0x2d145be3u),
                               reinterpret_cast<const void*>(0xe647b375u), 1);
        void* const record = RecordAt_56dbe0(Config(), 0xb);
        const unsigned char held = At<unsigned char>(record, 0xd);
        StoreRegion(held == 3 ? 0 : static_cast<unsigned char>(held + 1));
    } else if (wheel > Global<float>(NFS_AT(sharedFloatZero))) {
        SelectChildByKey_524920(Screen(this), reinterpret_cast<const void*>(0x091c4a50u),
                               reinterpret_cast<const void*>(0xe647b375u), 1);
        void* const record = RecordAt_56dbe0(Config(), 0xb);
        const unsigned char held = At<unsigned char>(record, 0xd);
        StoreRegion(held == 0 ? 3 : static_cast<unsigned char>(held - 1));
    }
    return 1;
}
} // namespace nfs::frontend
