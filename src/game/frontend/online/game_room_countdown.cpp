#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/game_room_members_detail.h"
#include "game/frontend/engine/fengine.h"

namespace nfs::frontend {
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
bool CurrentChildHasKeyInRange_524aa0(const char*, const void*, const void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::frontend {
namespace {
using namespace game_room_members;
constexpr unsigned kCountdown = 0xabf6f060u;
constexpr unsigned kCountdownFrame = 0xc52b0819u;
constexpr unsigned kCountdownCaption = 0x6e266928u;
constexpr unsigned kActive = 0x001ca7c0u;
constexpr unsigned kWarning = 0x02c856edu;
constexpr unsigned kUrgent = 0x7f4038d4u;
constexpr unsigned kInactive = 0x0016a259u;
constexpr unsigned kCountdownChanged = 0x971391a2u;
const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
const char* Package(volatile OnlineGameRoomScreen* screen) { return screen->base.packageName; }
void Select(volatile OnlineGameRoomScreen* screen, unsigned field, unsigned state) {
    SelectChildByKey_524920(Package(screen), Key(field), Key(state), 1);
}
} // namespace

void OnlineGameRoomScreen::EnsureCountdownState(unsigned state) {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    if (!CurrentChildHasKeyInRange_524aa0(Package(fields), Key(kCountdown), Key(state))) {
        // Native 539F55/86/AF reads the package again after the predicate.
        Select(fields, kCountdown, state);
    }
}

void OnlineGameRoomScreen::RefreshRaceCountdown() {
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    if (fields->countdownComplete != 0) return;
    if (SlotAt1c_78bcc0(sweep13::GetSingleton_79bac0()) == nullptr) return;
    const int count = net::RegistryRuntimePrefix::PollRaceClock(
        static_cast<net::RegistryRuntimePrefix*>(sweep13::GetSingleton_79bac0()));
    Global<int>(NFS_AT_INT(data_008F32BC)) = count;
    if (count > 0) {
        if (!CurrentChildHasKeyInRange_524aa0(Package(fields), Key(kCountdownFrame), Key(kActive))) {
            Select(fields, kCountdownFrame, kActive);
            Select(fields, kCountdownCaption, kActive);
            const char* const package = Package(fields);
            ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), kCountdownCaption, 0x250d0152u);
        }
        const int freshCount = Global<int>(NFS_AT_INT(data_008F32BC));
        EnsureCountdownState(freshCount > 10 ? kActive : (freshCount > 5 ? kWarning : kUrgent));
        const int displayedCount = Global<int>(NFS_AT_INT(data_008F32BC));
        const char* const package = Package(fields);
        FormatPackageText(const_cast<char*>(package), kCountdown,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D748) + 0x1c), displayedCount);
    } else if (count == 0) {
        const char* const package = Package(fields);
        FormatPackageText(const_cast<char*>(package), kCountdown,
            reinterpret_cast<const char*>(NFS_AT_INT(zeroDigitToken)));
        fields->countdownComplete = 1;
        if (At<unsigned>(Settings(), 0x13c) == 0) StartRace();
    } else if (!CurrentChildHasKeyInRange_524aa0(Package(fields), Key(kCountdown), Key(kInactive))) {
        Select(fields, kCountdown, kInactive);
        Select(fields, kCountdownFrame, kInactive);
        Select(fields, kCountdownCaption, kInactive);
    }
    BroadcastCountdownChanged();
}

void OnlineGameRoomScreen::BroadcastCountdownChanged() {
    // Keep the wrapper, but load its engine and each node's next link after callbacks.
    void* const heldWrapper = MessageHub();
    const unsigned holderWord = reinterpret_cast<unsigned>(At<void*>(heldWrapper, 0)) + 0xd8u;
    void* lookupWrapper = heldWrapper;
    if (holderWord != 0) {
        void* node = At<void*>(reinterpret_cast<void*>(holderWord), 8);
        if (node != nullptr) {
            do {
                static_cast<FEngine*>(At<void*>(heldWrapper, 0))->QueueMessage(
                    reinterpret_cast<void*>(kCountdownChanged), nullptr, node,
                    reinterpret_cast<void*>(~0u), nullptr);
                node = At<void*>(node, 4);
            } while (node != nullptr);
            lookupWrapper = MessageHub();
        }
    }
    const char* const package = static_cast<volatile OnlineGameRoomScreen*>(this)->base.packageName;
    if (package == nullptr) return;
    void* const owner = LookupName(lookupWrapper, package);
    if (owner == nullptr) return;
    void* const widget = FindByMatcher(owner, Key(kCountdown));
    if (widget != nullptr) At<unsigned>(widget, 0x1c) |= 0x02000000u;
}
} // namespace nfs::frontend
