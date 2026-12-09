#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/screens/track_selection_detail.h"
#include "game/race/parameters/custom_race.h"

namespace nfs::frontend {
using namespace track_selection_detail;
namespace {
enum Message : unsigned {
    Accept = 0x406415e3u,
    PreviousRegion = 0x5073ef13u,
    Leave = 0x911ab364u,
    PreviousTrack = 0x9120409eu,
    MouseWheel = 0x9803f6e2u,
    NextTrack = 0xb5971bf1u,
    Tick = 0xc98356bau,
    NextRegion = 0xd9feec59u,
    Open = 0xe1fde1d1u,
};
using SwitchScreenFn = void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned);
}
void TrackSelectionScreen::AcceptTrack() {
    auto* const subject = View(this)->selectedRace;
    if (subject == nullptr || At<unsigned char>(View(this)->selected, 0xc) != 0)
        return;
    CodeAt<void NFS_THISCALL(void*, void*)>(0x007a30c0u)(this, subject);
    if (At<int>(Config(), 0x18) == -1) {
        const unsigned kind = View(this)->selectedRace->RaceType();
        At<unsigned>(Config(), 0x18) = kind;
    }
    const char* const package = Screen(this);
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x2e76edfbu, package, 0);
}
void TrackSelectionScreen::SwitchTail(volatile unsigned* arguments, unsigned package) {
    // The native tail reuses the original four incoming cells, including
    // callers that retain an alias into that packet.
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = package;
    void* const screens = Screens();
    ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchScreenFn>(screens, Text(package), 0, 0, 0);
}
void TrackSelectionScreen::LeaveScreen(volatile unsigned* arguments) {
    World()->ClearCurrentRace();
    void* const config = Config();
    if ((At<unsigned>(config, 0x12c) & 0x48u) != 0)
        At<unsigned>(config, 0x18c) = 0;
    else
        At<unsigned>(RecordAt_56dbe0(config, 0xb), 0) = 0;
    const bool online = (At<unsigned>(Config(), 0x12c) & 0x48u) != 0;
    SwitchTail(arguments, online ? NFS_AT(rdata_0089B044) : NFS_AT(rdata_0089D1F0));
}
void TrackSelectionScreen::OpenRace(volatile unsigned* arguments) {
    auto* const subject = View(this)->selectedRace;
    if (subject != nullptr) {
        void* const config = Config();
        if ((At<unsigned char>(config, 0x12c) & 4u) != 0 &&
            At<unsigned char>(config, 0) == 2 && subject->RaceType() == 2) {
            auto* const selected = View(this)->selectedRace;
            auto* const made = ::nfs::race::RaceDatabase::CreateCustomRace(World(), selected);
            reinterpret_cast<::nfs::race::CustomRace*>(made)->SetOpponentCount(1);
            ::nfs::race::CustomRace::SetCopsEnabled(
                reinterpret_cast<::nfs::race::CustomRace*>(made), 0u);
            World()->SelectCurrentRace(made, 0);
            ::nfs::race::RaceDatabase::RetireCustomRace(World(), made);
            SwitchTail(arguments, NFS_AT(rdata_0089FC14));
            return;
        }
    }
    const unsigned selected = reinterpret_cast<unsigned>(View(this)->selectedRace);
    void* const screens = Screens();
    ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchScreenFn>(screens, Text(NFS_AT(rdata_0089FC24)), selected, 0, 0);
    PublishFields();
}
void TrackSelectionScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    switch (message) {
    case Accept:
        AcceptTrack();
        break;
    case Leave:
        LeaveScreen(arguments);
        break;
    case PreviousTrack:
        StepTrack(-1);
        break;
    case NextTrack:
        StepTrack(1);
        break;
    case MouseWheel:
        HandleMouseWheel();
        break;
    case Tick:
        ::nfs::frontend::UITrackMapStreamer::InitializeParts(
            static_cast<::nfs::frontend::UITrackMapStreamer*>(&map));
        break;
    case PreviousRegion: {
        const unsigned char held = At<unsigned char>(RecordAt_56dbe0(Config(), 0xb), 0xd);
        StoreRegion(held == 0 ? 3 : static_cast<unsigned char>(held - 1));
        break;
    }
    case NextRegion: {
        const unsigned char held = At<unsigned char>(RecordAt_56dbe0(Config(), 0xb), 0xd);
        StoreRegion(held == 3 ? 0 : static_cast<unsigned char>(held + 1));
        break;
    }
    case Open:
        OpenRace(arguments);
        break;
    default:
        break;
    }
}
} // namespace nfs::frontend
