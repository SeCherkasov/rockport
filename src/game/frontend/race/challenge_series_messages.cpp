#include "core/hook.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/race/challenge_selection.h"
#include "game/frontend/race/challenge_series_detail.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kUseCurrentCar=0x1a2826e1u;
constexpr unsigned kUseChallengeCar=0x5f5e3886u;
constexpr unsigned kAccept=0x0c407210u;
constexpr unsigned kBack=0x911ab364u;
constexpr unsigned kShowPreview=0xc3960eb9u;
constexpr unsigned kCarChosen=0xd05fc3a3u;
constexpr unsigned kRefreshMap=0xc98356bau;
constexpr unsigned kChooseCar=0xc519bfc3u;
using Dialog=void*(void*,const char*,int,unsigned,unsigned,unsigned,unsigned,unsigned,int,unsigned);
void SelectPreview(ChallengeSeriesScreen* screen,unsigned script) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(Package(screen)), 0x99344537u, script, 1);
}
} // namespace

// 0x007A40E0: the row sees Accept before the screen reads the selection.
void NFS_THISCALL PublishChallengeRow(const ChallengeRaceRow* row, unsigned message,
                                     unsigned, unsigned, unsigned) {
    if (message == kAccept)
        challenge_selection::PendingEvent() = row->locked ? nullptr : row->race;
}

void ChallengeSeriesScreen::StartSelectedRace(race::RaceParameters* event) {
    auto* const item=race::RaceDatabase::CreateCustomRace(Database(), event);
    Database()->SelectCurrentRace(item,0);
    race::RaceDatabase::RetireCustomRace(Database(),item);
    Teardown_57eca0();
}
void ChallengeSeriesScreen::AskRestartDialog() {
    const unsigned char flag=At<unsigned char>(Hub(),0x91);
    CodeAt<Dialog>(0x00598c00u)(Package(this),reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),3,
        0x317d3005u,0x8cd532a0u,kUseChallengeCar,kUseCurrentCar,0x34dc1bcfu,flag==0,0x6f5401d1u);
}
void ChallengeSeriesScreen::HandleMessage(volatile unsigned* arguments) {
    // Native holds all four values before the base callback; the physical
    // words remain separately writable for the Back arm.
    const unsigned message=arguments[0];
    const unsigned second=arguments[1];
    const unsigned third=arguments[2];
    const unsigned fourth=arguments[3];
    ArrayScroller::DispatchFromOwner(this, message, second, third, fourth);
    switch (message) {
    case kUseCurrentCar:
        At<unsigned char>(Hub(),0x91)=0;
        StartSelectedRace(challenge_selection::PendingEvent());
        break;
    case kUseChallengeCar:
        At<unsigned char>(Hub(),0x91)=1;
        StartSelectedRace(challenge_selection::PendingEvent());
        break;
    case kAccept:
        if (challenge_selection::PendingEvent()==nullptr) {
            Dispatch_4ae8f0(Global<void*>(NFS_AT(bss_00911FA8)),7);
        } else {
            CodeAt<Dialog>(0x00598c00u)(Package(this),reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),1,
                0x70e01038u,0x417b25e4u,kCarChosen,0x34dc1bcfu,0x34dc1bcfu,1,0x77cf03c5u);
        }
        break;
    case kBack: {
        arguments[3]=0;
        arguments[2]=0;
        arguments[1]=0;
        arguments[0]=NFS_AT(rdata_0089AE54);
        ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*,const char*,unsigned,unsigned,unsigned)>(
            Engine(),reinterpret_cast<const char*>(arguments[0]),arguments[1],arguments[2],arguments[3]);
        break;
    }
    case kShowPreview: SelectPreview(this,0x001744b3u); break;
    case kCarChosen: {
        const int bit=IndexOfBit_572ff0(third);
        ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(0,static_cast<unsigned>(bit));
        if (At<unsigned char>(Hub(),0x86)!=0) AskRestartDialog();
        else StartSelectedRace(challenge_selection::PendingEvent());
        break;
    }
    case kRefreshMap:
        ::nfs::frontend::UITrackMapStreamer::InitializeParts(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(mapStreamer));
        break;
    case kChooseCar:
        if (Selected(this)->race->NameHash()!=0) return;
        SelectPreview(this,0x0016a259u);
        sweep52::SetPrompt_525d50(Global<const char*>(NFS_AT(data_00905E30)),static_cast<const char*>(Package(this)));
        break;
    default: break;
    }
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x007a40e0, nfs::frontend::PublishChallengeRow);
NFS_DIAGNOSTIC_CODE(0x007a40e0, nfs::frontend::PublishChallengeRow);
