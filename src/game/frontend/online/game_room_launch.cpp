#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/legacy/richpresence.h"
#include "game/frontend/online/game_room_members_detail.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/opaque.h"

namespace nfs::frontend {
void* NFS_THISCALL SlotAt8_78bbe0(void*);
void* SingletonAt9b4c08();
unsigned FindOrFallback(unsigned);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, ...);
void* PostText_5985c0(unsigned, unsigned, unsigned, unsigned, ...);
void NFS_THISCALL Push_56e300(void*, void*);
}
namespace nfs::net {
int NFS_THISCALL LockedFlush_798340(void*);
void* OnceObject_793910();
}
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::sweep17 { int SendMessage_838360(void*, void*, unsigned, void*, void*); }
namespace nfs::frontend {
namespace {
using namespace game_room_members;
constexpr unsigned kAccept = 0x417b2601u;
constexpr unsigned kLaunchRejected = 0xd99cfe5eu;
constexpr unsigned kLaunchCancelled = 0xd616e55au;
constexpr unsigned kLaunchingNotice = 0x9c6e60a4u;
float Constant(unsigned address) { return *OpaqueAt<const float>(address); }
void ShowLaunchFailure(const char* heldPackage, unsigned text) {
    ShowOneButton_598970(reinterpret_cast<unsigned>(heldPackage), NFS_AT_INT(sharedZeroSentinel),
        1, kAccept, ~0u, ~0u, text);
}
} // namespace

void OnlineGameRoomScreen::StartRace() {
    void* const lobby = ::nfs::net::RosterOwnerPrefix::Instance();
    void* const room = SlotAt8_78bbe0(lobby);
    if (At<int>(room, 0x20c) < 2) {
        const char* const heldPackage = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
        ShowLaunchFailure(heldPackage, NFS_AT_INT(rdata_0089CA70));
        return;
    }
    net::LockedFlush_798340(sweep04::GetSingleton_79a9e0());
    const int answer = net::RosterOwnerPrefix::RequestRaceStatistics(
        static_cast<net::RosterOwnerPrefix*>(lobby),
        reinterpret_cast<unsigned>(&game_room_entries::LaunchCallback), reinterpret_cast<unsigned>(this));
    if (answer <= 0) {
        unsigned failure = kLaunchRejected;
        if (answer == 0) {
            net::RosterOwnerPrefix::RequestClearRaceProgress(
                static_cast<net::RosterOwnerPrefix*>(lobby), 0, 0);
            failure = kLaunchCancelled;
        }
        PublishLaunchFailure(failure);
        return;
    }
    if ((At<unsigned>(Settings(), 0x12c) & 0x40u) == 0) InviteLaunchParticipants();
    Push_56e300(Field(Settings(), 0x134), reinterpret_cast<void*>(3));
    ArmLaunchDeadline();
}

void OnlineGameRoomScreen::PublishLaunchFailure(unsigned textHash) {
    // Native 522AF5 holds the package before localization, not after it.
    const char* const heldPackage = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
    const unsigned text = FindOrFallback(textHash);
    ShowLaunchFailure(heldPackage, text);
}

void OnlineGameRoomScreen::InviteLaunchParticipants() {
    volatile unsigned* const first = reinterpret_cast<volatile unsigned*>(NFS_AT_INT(bss_0091C1AC));
    for (unsigned index = 0; index != 32; ++index) {
        if (first[index] == 0) continue;
        void* const service = SingletonAt9b4c08();
        const unsigned participant = first[index];
        void* const context = At<void*>(service, 0xf8);
        sweep17::SendMessage_838360(context, reinterpret_cast<void*>(participant), 2, nullptr, nullptr);
    }
    static_cast<net::RichPresence*>(net::OnceObject_793910())->SetTag(5);
}

void OnlineGameRoomScreen::ArmLaunchDeadline() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    const char* const heldPackage = fields->base.packageName;
    fields->dialog = nullptr;
    PostText_5985c0(reinterpret_cast<unsigned>(heldPackage), NFS_AT_INT(sharedZeroSentinel), 1, kLaunchingNotice);
    const long double ticks = static_cast<long double>(Global<int>(NFS_AT_INT(publishedWallClockTicks)));
    const long double wide = (ticks * Constant(NFS_AT_INT(sharedQuarterMillisecond)) +
        Constant(NFS_AT_INT(rdata_0089CA9C))) * Constant(NFS_AT_INT(sharedFloat4000)) +
        Constant(NFS_AT_INT(sharedGeneralHalf));
    fields->deadline = math::IntegerConversion::ToInt32(wide);
    fields->deadlineArmed = 1;
}

unsigned OnlineGameRoomScreen::HandleLaunchResult(volatile unsigned* arguments) {
    void* const prompt = reinterpret_cast<void*>(arguments[0]);
    if (At<void*>(prompt, 0xc) != nullptr) {
        const unsigned text = FindOrFallback(kLaunchRejected);
        // Borrow the true target word after localization, as 513585 does.
        auto* const target = reinterpret_cast<volatile OnlineGameRoomScreen*>(arguments[1]);
        target->launchError.button = kAccept;
        target->launchError.first = -1;
        target->launchError.second = -1;
        target->launchError.text = text;
        target->launchErrorPending = 1;
    }
    void* const settings = Field(Settings(), 0x134);
    const unsigned displaced = At<unsigned>(settings, 0x68);
    Push_56e300(settings, reinterpret_cast<void*>(2));
    return displaced;
}
} // namespace nfs::frontend
