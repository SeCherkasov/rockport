#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/online/game_room_ping_rows.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
const void* Key(unsigned key) { return reinterpret_cast<const void*>(key); }

// A transition borrows the screen and reuses one name buffer for all three
// circles. The final status key is read only after those transitions finish.
template<auto Table>
class PingRowTransition {
public:
    PingRowTransition(BaseScreen& screen, unsigned row) : screen_(screen), row_(row) {
        unsigned* const words = reinterpret_cast<unsigned*>(name_);
        words[0] = 0;
        words[1] = 0;
        words[2] = 0;
        words[3] = 0;
        words[4] = 0;
        words[5] = 0;
        words[6] = 0;
        words[7] = 0;
    }

    void ShowModerate() {
        if (!HasStatusRow()) return;
        for (int number = 1; number <= 2; ++number) {
            ShowCircle(number, 0x76d72a2du);
        }
        ShowCircle(3, 0xccfau);
        HideStatus();
    }

    void ShowPoor() {
        if (!HasStatusRow()) return;
        ShowCircle(1, 0x2d02fcd6u);
        for (int number = 2; number <= 3; ++number) {
            ShowCircle(number, 0xccfau);
        }
        HideStatus();
    }

private:
    unsigned ResolveCircleKey(int number) {
        ::nfs::str::FormatIgnoringSize(name_, 0x20,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089DCE8)), row_, number);
        const unsigned hash = ::nfs::str::HashUpperUnsigned(name_);
        const char* const package = screen_.packageName;
        void* found = nullptr;
        if (package != nullptr) {
            void* const owner = LookupName(Hub(), package);
            if (owner != nullptr) {
                found = FindByMatcher(owner, Key(hash));
            }
        }
        // The native operation reads this word even when lookup failed.
        return At<unsigned>(found, 0x10);
    }

    void ShowCircle(int number, unsigned animation) {
        SelectAnimation(ResolveCircleKey(number), animation);
    }

    void SelectAnimation(unsigned key, unsigned animation) {
        const char* const package = screen_.packageName;
        if (package != nullptr) {
            void* const owner = LookupName(Hub(), package);
            if (owner != nullptr) {
                void* const record = FindByMatcher(owner, Key(key));
                if (record != nullptr) {
                    void* const state = At<void*>(record, 0x54);
                    if (state != nullptr && At<unsigned>(state, 0x30) == animation &&
                        At<int>(state, 0x10) <= At<int>(state, 0xc)) {
                        return;
                    }
                }
            }
        }
        // Lookup callbacks can change the package or its entries.
        const char* const again = screen_.packageName;
        if (again == nullptr) return;
        void* const owner = LookupName(Hub(), again);
        if (owner == nullptr) return;
        void* const entry = FindByMatcher(owner, Key(key));
        if (entry == nullptr) return;
        void* const child = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(Key(animation));
        if (child == nullptr) return;
        static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child, 0);
        At<unsigned>(child, 0x10) = 0;
    }

    bool HasStatusRow() const {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        if constexpr (usesGameRoomPingRows<Table>) return row_ <= gameRoomPingRowCount;
#endif
        return true;
    }

    void HideStatus() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        if constexpr (usesGameRoomPingRows<Table>) {
            SelectAnimation(GameRoomPingRowKey(row_), 0x16a259u);
            return;
        }
#endif
        SelectAnimation(*(::nfs::OpaqueAt<unsigned>(Table.Address()) + row_), 0x16a259u);
    }

    BaseScreen& screen_;
    unsigned row_;
    char name_[0x20];
};
} // namespace

// Canonical thiscall entries can arrive with only DWORD stack alignment.
void NFS_THISCALL __attribute__((force_align_arg_pointer))
OptionScrollScreen::ShowModeratePing(OptionScrollScreen* screen, unsigned row) {
    PingRowTransition<NFS_COPY_LOCATION(data_008F3288)> transition(screen->base, row);
    transition.ShowModerate();
}
void NFS_THISCALL __attribute__((force_align_arg_pointer))
OptionScrollScreen::ShowPoorPing(OptionScrollScreen* screen, unsigned row) {
    PingRowTransition<NFS_COPY_LOCATION(data_008F3288)> transition(screen->base, row);
    transition.ShowPoor();
}
void NFS_THISCALL __attribute__((force_align_arg_pointer))
OnlineGameRoomScreen::ShowModeratePing(OnlineGameRoomScreen* screen, unsigned row) {
    PingRowTransition<NFS_COPY_LOCATION(data_008F32FC)> transition(screen->base, row);
    transition.ShowModerate();
}
void NFS_THISCALL __attribute__((force_align_arg_pointer))
OnlineGameRoomScreen::ShowPoorPing(OnlineGameRoomScreen* screen, unsigned row) {
    PingRowTransition<NFS_COPY_LOCATION(data_008F32FC)> transition(screen->base, row);
    transition.ShowPoor();
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00536670, nfs::frontend::OptionScrollScreen::ShowModeratePing);
NFS_DIAGNOSTIC_CODE(0x00536670, nfs::frontend::OptionScrollScreen::ShowModeratePing);
NFS_BIND_CODE(0x00536ac0, nfs::frontend::OptionScrollScreen::ShowPoorPing);
NFS_DIAGNOSTIC_CODE(0x00536ac0, nfs::frontend::OptionScrollScreen::ShowPoorPing);
NFS_BIND_CODE(0x00538540, nfs::frontend::OnlineGameRoomScreen::ShowModeratePing);
NFS_DIAGNOSTIC_CODE(0x00538540, nfs::frontend::OnlineGameRoomScreen::ShowModeratePing);
NFS_BIND_CODE(0x00538990, nfs::frontend::OnlineGameRoomScreen::ShowPoorPing);
NFS_DIAGNOSTIC_CODE(0x00538990, nfs::frontend::OnlineGameRoomScreen::ShowPoorPing);
