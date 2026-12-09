#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL ScrollNext_5a8c50(void* self);;
using ScrollNext_5a8c50Fn = unsigned char NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned BitOfIndex_573020(unsigned index);

void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self);
void NFS_THISCALL Push_56e300(void* self, void* value);
void NFS_THISCALL Refill_554ad0(void* self);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL RemoveByHandler_793170(void* self, unsigned key, unsigned char every);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// 0x55BFD0: existing OptionScrollScreen controller, native4 thiscall4.
// Preserve the raw first pointer and two unread words; void RET 0x10.
// No allocation extent or native cleanup policy is inferred here.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Ours.
using SingletonFn = void*();
// 0x00793170 -- nfs::net::RemoveByHandler_793170. thiscall, `ret 8`.
using RemoveFn = void NFS_THISCALL(void* self, unsigned key,
                                   unsigned char every);
// 0x0056E300 -- nfs::frontend::Push_56e300. thiscall, `ret 4`.
using PushFn = void NFS_THISCALL(void* self, void* value);
// 0x00525940 -- nfs::frontend::OpenScreen_525940. thiscall, `ret 0x10`; the
// original reaches it by a tail jump, writing over its own argument slots.
using OpenFn = void NFS_THISCALL(void* self, unsigned char* name, void* payload,
                                 void* extra, char quiet);
// 0x00524920 -- nfs::frontend::SelectChildByKey_524920. cdecl, four arguments.
using SelectFn = void(const char* screen, const void* key, const void* childKey,
                      char alsoClear);
// 0x00573020 -- nfs::frontend::BitOfIndex_573020. cdecl, one argument.
using BitFn = unsigned(unsigned index);

// Every plain thiscall helper below takes the screen and nothing else.
using MethodFn = void NFS_THISCALL(void* self);
// 0x0054AB00 and 0x005A8C50 answer in eax; the named seats drop it.
using Method54ab00Fn = unsigned NFS_THISCALL(void* self);
using Method5a8c50Fn = unsigned char NFS_THISCALL(void* self);
// 0x00586550 -- thiscall, plain `ret`, the answer in eax.
using AskFn = unsigned NFS_THISCALL(void* self);
// 0x0079C7D0 -- thiscall, `ret 8`.
using ModeFn = void NFS_THISCALL(void* self, int mode, unsigned kind);
// 0x0056C6E0 and 0x00533460 -- cdecl, one argument.
using DropFn = void(void* value);

constexpr auto kScreens = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kEntered = NFS_DATA_LOCATION(bss_0091CAE0);
constexpr auto kAsked = NFS_DATA_LOCATION(bss_0091CA74);
constexpr auto kLive = NFS_DATA_LOCATION(onlineManagerStorage);

void Open(unsigned name, void* extra) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenFn>(
        Global<void*>(NFS_LOCATION_ADDRESS(kScreens)), reinterpret_cast<unsigned char*>(name),
        nullptr, extra, 0);
}

// The three rows of 0xC519BFC4 differ only in the mode they hand on and the
// child they select.
void PickRow(void* self, int mode, unsigned child) {
    void* const owner = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
    ::nfs::CodeAt<ModeFn>(0x0079c7d0u)(owner, mode,
                                           At<unsigned char>(self, 0x1c4));
    ::nfs::Named<SelectFn>(&::nfs::frontend::SelectChildByKey_524920)(
        At<const char*>(self, 0x10), reinterpret_cast<const void*>(0x551015cdu),
        reinterpret_cast<const void*>(child), 1);
}

}  // namespace

void OptionScrollScreen::CancelSessionRequest() {
    ::nfs::frontend::OwnedDialogSession::Dismiss(this->field_1a0);
    this->field_1a0 = nullptr;
    ::nfs::Named<RemoveFn>(&::nfs::net::RemoveByHandler_793170)(
        ::nfs::net::LobbyCore::Global(),
        CodeAddress(0x00522210u), 1);
    this->field_195 = 1;
    void* const registry = Global<void*>(NFS_LOCATION_ADDRESS(kRegistry));
    if (At<unsigned>(registry, 0x19c) != 3) {
        return;
    }
    ::nfs::Named<PushFn>(&::nfs::frontend::Push_56e300)(
        static_cast<unsigned char*>(registry) + 0x134,
        reinterpret_cast<void*>(2));
}

void OptionScrollScreen::CompleteSessionJoin() {
    ::nfs::CodeAt<MethodFn>(0x005130c0u)(this);
    ::nfs::CodeAt<MethodFn>(0x00513180u)(this);
    if (this->field_1ab == 1) {
        void* const pending = this->field_19c;
        this->field_1ab = 0;
        if (pending != nullptr) {
            ::nfs::frontend::OwnedDialogSession::Dismiss(pending);
            this->field_19c = nullptr;
        }
        At<unsigned char>(Global<void*>(NFS_LOCATION_ADDRESS(kEntered)), 0x01) = 1;
        const int index = At<signed char>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x0c);
        const unsigned bit = ::nfs::Named<BitFn>(&::nfs::frontend::BitOfIndex_573020)(
            static_cast<unsigned>(index));
        Open(NFS_AT(rdata_0089AE20), reinterpret_cast<void*>(bit));
        return;
    }
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kLive)) == 0u) {
        return;
    }
    ::nfs::frontend::OptionScrollScreen::AnnounceSessionNotice(this);
    OptionScrollScreen::PollSessionTimeout(this);
    OptionScrollScreen::PollSessionTotals(this);
    if (this->field_260 == 0) {
        return;
    }
    this->ApplySelectedMode();
}

void OptionScrollScreen::RefreshSessionResponse() {
    Global<unsigned>(NFS_LOCATION_ADDRESS(kAsked)) =
        ::nfs::CodeAt<AskFn>(0x00586550u)(this);
    this->JoinSelectedSession();
    const unsigned word = At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x12c);
    this->field_c =
        static_cast<unsigned char>((~(word >> 6)) & 1u);
}

void NFS_THISCALL OptionScrollScreen::HandleSessionMessage(
    OptionScrollScreen* room, unsigned message, void* first,
    unsigned second, unsigned third) {
    (void)second;
    (void)third;

    switch (message) {
        case 0x08905384u:
            room->field_258 = 0;
            room->JoinSelectedSession();
            return;

        case 0x023f1bfau:
            room->field_195 = 0;
            return;

        case 0x00ca4ce1u:
            room->CancelSessionRequest();
            return;

        case 0x0b1fb0b6u:
        case 0xb5af2461u:
            ::nfs::frontend::OptionScrollScreen::WithdrawSessionNotice(room);
            return;

        case 0x0c407210u:
        case 0x406415e3u:
            ::nfs::frontend::OptionScrollScreen::RefreshSessionJoinPrompt(room);
            return;

        case 0x35f8620bu:
            ::nfs::Named<MethodFn>(&::nfs::frontend::Refill_554ad0)(room);
            return;

        case 0x59337816u:
            room->JoinSelectedSession();
            return;

        case 0x72619778u:
            if (room->field_194 == 0) {
                return;
            }
            ::nfs::Named<MethodFn>(&::nfs::frontend::DispatchEdgeCode_5a8cb0)(
                reinterpret_cast<unsigned char*>(room) + 0x2c);
            room->RefreshSessionRows();
            return;

        case 0x911c0a4bu:
            if (room->field_194 == 0) {
                return;
            }
            ::nfs::Named<::nfs::frontend::ScrollNext_5a8c50Fn>(&::nfs::frontend::ScrollNext_5a8c50)(
                reinterpret_cast<unsigned char*>(room) + 0x2c);
            room->RefreshSessionRows();
            return;

        case 0x7eabca56u:
            OptionScrollScreen::SyncSessionSelection(room, first);
            return;

        case 0x904aca43u:
            ::nfs::CodeAt<DropFn>(0x00533460u)(room->field_10);
            return;

        case 0x911ab364u:
            Open(NFS_AT(rdata_0089B044), nullptr);
            return;

        case 0x9803f6e2u:
            if (room->field_258 != 0) {
                return;
            }
            OptionScrollScreen::UpdateSessionFilters(room);
            return;

        case 0x9120409eu:
            room->field_264 = room->field_264 - 1u;
            OptionScrollScreen::PublishSessionPosition(room);
            return;

        case 0xb5971bf1u:
            room->field_264 = room->field_264 + 1u;
            OptionScrollScreen::PublishSessionPosition(room);
            return;

        case 0xabc08912u:
            room->field_194 =
                At<unsigned>(first, 0x10) == 0x980822b3u ? 1 : 0;
            return;

        case 0xbd6234afu:
            room->field_258 = 0;
            room->field_1a8 = 0;
            room->JoinSelectedSession();
            return;

        case 0xc519bfc3u:
            At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x184) = 1;
            Open(NFS_AT(rdata_0089DEEC), nullptr);
            return;

        case 0xc519bfc4u:
            switch (room->field_264) {
                case 1:
                    PickRow(room, 1, 0x001b20c2u);
                    return;
                case 2:
                    PickRow(room, 3, 0x001b20c3u);
                    return;
                case 3:
                    PickRow(room, 0, 0x001b20c4u);
                    return;
                default:
                    return;
            }

        case 0xc98356bau:
            room->CompleteSessionJoin();
            return;

        case 0xda5b8712u:
            room->RefreshSessionResponse();
            return;

        case 0xf7f19667u:
            room->field_258 = 0;
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055bfd0, nfs::frontend::OptionScrollScreen::HandleSessionMessage);
NFS_DIAGNOSTIC_CODE(0x0055bfd0, nfs::frontend::OptionScrollScreen::HandleSessionMessage);
