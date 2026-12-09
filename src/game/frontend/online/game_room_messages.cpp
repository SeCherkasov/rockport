#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/cursor_state.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/packages/fepackage.h"
#include "game/net/legacy/richpresence.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/widgets/chat_text_scroller.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/manager/manager.h"

#include "core/fill.h"
#include "game/net/rooms/lobbychat.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_THISCALL ResumePeerSession_79e230(void* self);
using ResumePeerSession_79e230Fn = int NFS_THISCALL(void* self);
}

namespace nfs::frontend {
void NFS_THISCALL AnnounceFour_572ed0(void* self);
void NFS_THISCALL SetScaled_50d9f0(void* self, float value);
void NFS_THISCALL StepListPointer_5a5540(void* self);
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
void* SingletonAt9b4c08();
}
namespace nfs::net {
void NFS_THISCALL Shut_79d750(void* self);
void* OnceObject_793910();
}
namespace nfs::str {
int Compare(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_79bac0();
}
namespace nfs::sweep48 {
void NFS_THISCALL PopModal_5425d0(void* self);
void NFS_THISCALL StepList_54ad10(void* self, int delta);
}
namespace nfs::world {
void NFS_THISCALL Advance_7617d0(void* self);
}

namespace nfs::frontend {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

using CompareFn = int(const char* left, const char* right);

using FormatFn = int(char* sink, int size, const char* format, ...);

using FirstEntryFn = void* NFS_THISCALL(void* screens);


using RaiseFn = void NFS_THISCALL(void* screens, const char* name,
                                  void* payload, void* extra, char quiet);
using PurgeFn = void NFS_THISCALL(void* screens, void* screen);


using MarkFn = void(void* screen, unsigned key);

using ApplyFn = void(void* screen, int flag);

using PlainStepFn = void(void* what);

using DropFn = void(unsigned handle);

using CheckFn = unsigned char(unsigned counter);


using PostFourFn = unsigned(void* screen, const char* file, unsigned third,
                            unsigned hash);
using PostSevenFn = unsigned(void* screen, const char* file, unsigned third,
                             unsigned fourth, unsigned fifth, unsigned sixth,
                             unsigned found);
using PostSixFn = unsigned(void* screen, const char* file, unsigned third,
                           unsigned fourth, unsigned fifth, unsigned hash);
using PostTenFn = unsigned(void* screen, const char* file, unsigned third,
                           unsigned fourth, unsigned fifth, unsigned sixth,
                           unsigned seventh, unsigned eighth, unsigned ninth,
                           unsigned hash);

using AnnounceLineFn = void NFS_THISCALL(void* self, unsigned key,
                                         unsigned flag, const char* first,
                                         const char* second, unsigned kind);

using NameOfFn = const char* NFS_THISCALL(void* self);

using AnnounceFn = void NFS_THISCALL(void* owner, unsigned key);
using IndexOfFn = int NFS_THISCALL(void* list, void* entry);
using RelayoutFn = void NFS_THISCALL(void* list, int flag);

using IndexOfKeyFn = int NFS_THISCALL(void* self, unsigned key);

using StepListFn = void NFS_THISCALL(void* self, int direction);


using StoreDeadlineFn = void NFS_THISCALL(void* slot, float value);

using SelfFn = void NFS_THISCALL(void* self);

using Self5a8c50Fn = unsigned char NFS_THISCALL(void* self);


using BroadcastFn = int (void* what, int first, int second);

using SingletonFn = void*();

using SlotFn = void* NFS_THISCALL(void* self);

using OneWordFn = void NFS_THISCALL(void* self, unsigned value);



using IsSetFn = unsigned char();

constexpr auto kScreens = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRoom = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kPeer = [] { return ::nfs::net::SessionRingOwner::GlobalAddress(); };
constexpr auto kTicks = NFS_DATA_LOCATION(publishedWallClockTicks);
constexpr auto kStamp = NFS_DATA_LOCATION(bss_0091D4A8);
constexpr auto kMode = NFS_DATA_LOCATION(data_008F32BC);
constexpr auto kCarried = NFS_DATA_LOCATION(bss_0091CA80);
constexpr auto kScale = NFS_DATA_LOCATION(sharedQuarterMillisecond);
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);

void* Screens() { return Global<void*>(NFS_LOCATION_ADDRESS(kScreens)); }
void* Registry() { return Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)); }

bool Offline() {
    return ((At<unsigned>(Registry(), 0x12c) >> 6) & 1u) != 0u;
}

bool Settled() {
    const int difference =
        static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks)) - Global<unsigned>(NFS_LOCATION_ADDRESS(kStamp)));
    const long double scaled =
        static_cast<long double>(difference) * Global<float>(NFS_LOCATION_ADDRESS(kScale));
    return !(scaled < NFS_OBJ(data_008F42C0));
}

} // namespace

void OnlineGameRoomScreen::RelayoutAndNotify() {
    void* const self = this;

    void* const child = At<void*>(self, 0x5c);
    if (child != nullptr) {
        ::nfs::CodeAt<AnnounceFn>(0x00586760u)(child, 0x249db7b7u);
    }
    ::nfs::CodeAt<RelayoutFn>(0x005926b0u)(Field(self, 0x30), 1);
    if (static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen != 0) return;
    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->UpdateSelectionLabel();

}

void OnlineGameRoomScreen::SelectThree(unsigned childKey) {
    void* const self = this;

    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0xfc8c5406u, childKey, 1);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0xcd3f1d2fu, childKey, 1);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0x5d974277u, childKey, 1);

}

void OnlineGameRoomScreen::RoomNameChanged() {
    void* const self = this;

    static_cast<volatile OnlineGameRoomScreen*>(self)->pendingDialog = 0u;

    void* const base = Field(*static_cast<void**>(Screens()), 0xd8);
    void* entry = nullptr;
    if (base != nullptr) {
        entry = At<void*>(base, 0x0c);
        while (entry != nullptr && At<void*>(entry, 0x20) == nullptr) {
            entry = At<void*>(entry, 0x08);
        }
    }
    entry = ::nfs::Opaque(entry);

    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(At<const char*>(entry, 0x0c),
                                              static_cast<volatile OnlineGameRoomScreen*>(self)->base.packageName) !=
        0) {
        ::nfs::CodeAt<PurgeFn>(0x00525a70u)(Screens(), At<void*>(self, 0x10));
    }

    if (!Offline()) {
        ::nfs::CodeAt<BroadcastFn>(0x00838420u)(
            At<void*>(::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8), 0, 0);
        auto* const invitation = ::nfs::net::ChallengeReplies::ActiveLobbyInvitation();
        ::nfs::net::ChallengeReplies::CloseExchange(invitation, 1);
    }

    static_cast<volatile OnlineGameRoomScreen*>(self)->roomNameChanged = 1u;
    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->RequestLeave();

}

void OnlineGameRoomScreen::Poll() {
    void* const self = this;

    if (static_cast<void* const volatile&>(::nfs::frontend::ActiveInGameDialogSlot()) != nullptr) return;
    if (::nfs::CodeAt<SlotFn>(0x0078b260u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPeer))) != nullptr) {
        return;
    }

    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->AnnounceRoomName();
    ::nfs::CodeAt<SelfFn>(0x00513390u)(self);
    ::nfs::CodeAt<SelfFn>(0x00513520u)(self);
    ::nfs::CodeAt<SelfFn>(0x005134b0u)(self);
    CompleteClosing(this);
    PublishSettings();
    RefreshReadyState();

    void* const screen = At<void*>(self, 0x10);
    if (::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
            ::nfs::net::RosterOwnerPrefix::Instance()) != nullptr) {
        ::nfs::CodeAt<MarkFn>(0x00527df0u)(screen, 0xb8a7c6ceu);
        ::nfs::CodeAt<MarkFn>(0x00527df0u)(screen, 0x1ac94ca9u);
        ::nfs::CodeAt<MarkFn>(0x00527df0u)(screen, 0x6208c3f7u);
    } else {
        ::nfs::CodeAt<MarkFn>(0x00527db0u)(screen, 0xb8a7c6ceu);
        ::nfs::CodeAt<MarkFn>(0x00527db0u)(screen, 0x1ac94ca9u);
        ::nfs::CodeAt<MarkFn>(0x00527db0u)(screen, 0x6208c3f7u);
    }

    if (At<unsigned char>(::nfs::net::LobbyCore::Global(), 0x71) ==
            1 &&
        ::nfs::net::ReportingRuntime::PeerCount(
            ::nfs::net::ReportingRuntime::Global()) == 0u) {
        ::nfs::net::OnlineManager::StopSession(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRoom)), 1);
        static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->RequestLeave();
        ::nfs::CodeAt<OneWordFn>(0x0079e610u)(
            ::nfs::net::LobbyCore::Global(), 1);
        static_cast<volatile OnlineGameRoomScreen*>(self)->peerLeft = 1u;
    }

    if (static_cast<volatile OnlineGameRoomScreen*>(self)->pendingReadyCheck != 0u) {
        void* const record = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;
        bool go = true;
        if (record != nullptr) {
            if (At<unsigned>(record, 0x40) == 0u) go = false;
        } else {
            static_cast<volatile OnlineGameRoomScreen*>(self)->pendingReadyCheck = 0u;
        }
        if (go && At<unsigned>(self, 0x1168) != 0u) {
            ::nfs::frontend::OwnedDialogSession::Dismiss(At<unsigned>(self, 0x1168));
        }
    }

    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->FlushParticipantNames();
    ::nfs::net::PersonaRecordCache::PublishCarParameters(static_cast<::nfs::net::PersonaRecordCache::Storage*>(
        ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)()));

    if (Global<int>(NFS_LOCATION_ADDRESS(kRoom)) == 0) return;
    RefreshPingRows();
    if (static_cast<volatile OnlineGameRoomScreen*>(self)->deadlineArmed == 0) return;

    const long double deadline =
        static_cast<long double>(static_cast<volatile OnlineGameRoomScreen*>(self)->deadline) * Global<float>(NFS_LOCATION_ADDRESS(kScale));
    const long double now =
        static_cast<long double>(Global<int>(NFS_LOCATION_ADDRESS(kTicks))) * Global<float>(NFS_LOCATION_ADDRESS(kScale));
    if (!(now > deadline)) return;

    static_cast<volatile OnlineGameRoomScreen*>(self)->deadlineArmed = 0u;
    if (At<unsigned>(self, 0x1168) != 0u) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(At<unsigned>(self, 0x1168));
        At<unsigned>(self, 0x1168) = 0u;
    }

    const unsigned wanted = ::nfs::CodeAt<IsSetFn>(0x00735640u)() != 0
                                ? 0x9b90975bu
                                : 0xb62e143cu;
    ::nfs::CodeAt<PostSevenFn>(0x00598970u)(
        At<void*>(self, 0x10), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x417b2601u, 0x2c03fba3u,
        0x2c03fba3u, ::nfs::frontend::FindOrFallback(wanted));
    ::nfs::net::OnlineManager::StopSession(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRoom)),
                                              1);
    ::nfs::Named<::nfs::net::ResumePeerSession_79e230Fn>(&::nfs::net::ResumePeerSession_79e230)(
        ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)());

}

void OnlineGameRoomScreen::Tick() {
    void* const self = this;

    const int before = ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(
        Field(self, 0x30), static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum);
    ::nfs::Named<SelfFn>(&::nfs::frontend::StepListPointer_5a5540)(Field(self, 0x30));
    const int after = ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(
        Field(self, 0x30), static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum);
    if (before != after) RelayoutAndNotify();

    reinterpret_cast<::nfs::frontend::FEScrollBar*>(Field(self, 0xec))->UpdatePointer();

    if (::nfs::CodeAt<CheckFn>(0x0054e890u)(At<unsigned>(self, 0x1164)) != 0) {
        if (!Settled()) return;
        static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = 0u;
        ::nfs::CodeAt<AnnounceLineFn>(0x005865e0u)(
            self, 0x4162454cu, 0, Text(NFS_LOCATION_ADDRESS(kEmpty)), Text(NFS_LOCATION_ADDRESS(kEmpty)), 0x73u);
        return;
    }

    if (::nfs::CodeAt<CheckFn>(0x0054e890u)(At<unsigned>(self, 0xe4)) != 0) {
        ChatTextScroller::StepForward(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
    } else if (::nfs::CodeAt<CheckFn>(0x0054e890u)(At<unsigned>(self, 0xe8)) !=
               0) {
        ChatTextScroller::StepBack(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
    }

    switch (At<int>(self, 0x144)) {
        case -1:
        case -10000:
            ChatTextScroller::StepForward(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
            break;
        case 1:
        case 10000:
            ChatTextScroller::StepBack(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
            break;
        default:
            break;
    }

    const long double counter = static_cast<long double>(input::CursorState::Global().wheel);
    const float nought = NFS_OBJ(sharedFloatZero);
    if (counter == nought) return;
    if (counter > nought) {
        ChatTextScroller::StepForward(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
    } else if (counter < nought) {
        ChatTextScroller::StepBack(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
    }

}

void OnlineGameRoomScreen::PickCar() {
    void* const self = this;

    unsigned char* const record = At<unsigned char*>(self, 0x54);
    const char* const name = reinterpret_cast<const char*>(record + 0x2a);
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, Text(NFS_LOCATION_ADDRESS(kEmpty))) == 0) return;

    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
            name, ::nfs::frontend::SelectedIdentityStorage(
                      Field(Registry(), 0x134))) == 0) {
        ::nfs::frontend::ScreenPackageStack::PushAs<RaiseFn>(
            Screens(), Text(NFS_AT(rdata_0089EF64)), nullptr, nullptr, 0);
        static_cast<volatile OnlineGameRoomScreen*>(self)->carSelectionOpen = 1u;
        SelectThree(0x0016a259u);
        return;
    }

    static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 1u;
    Global<void*>(NFS_LOCATION_ADDRESS(kCarried)) = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;
    static_cast<volatile OnlineGameRoomScreen*>(self)->carRequestPending = 1u;
    ::nfs::net::PersonaRecordCache::RefreshMember(
        static_cast<::nfs::net::PersonaRecordCache::Storage*>(
            ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)()),
        reinterpret_cast<const char*>(
            static_cast<unsigned char*>(Global<void*>(NFS_LOCATION_ADDRESS(kCarried))) + 0x2a),
        reinterpret_cast<void*>(&OnlineGameRoomScreen::HandleCarSelectionResult), self);
    SelectThree(0x0016a259u);

}

void OnlineGameRoomScreen::AskToLeave(int mode) {
    void* const self = this;

    if (static_cast<volatile OnlineGameRoomScreen*>(self)->carRequestPending != 0) return;
    if (mode >= 0 && mode <= 5) return;
    static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 1u;
    static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = 0u;
    const unsigned key = At<unsigned>(Registry(), 0x13c) != 0u ? 0xbcf16979u
                                                               : 0xfe84c4d1u;
    static_cast<volatile OnlineGameRoomScreen*>(self)->pendingDialog = ::nfs::CodeAt<PostTenFn>(0x00598c00u)(
        At<void*>(self, 0x10), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x417b2601u, 0x1a294dadu,
        0xd828e52cu, 0x8d770e25u, 0x8d770e25u, 0, key);

}

void OnlineGameRoomScreen::LeaveRoom() {
    void* const self = this;

    ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked = 1u;
    ::nfs::Named<SelfFn>(&::nfs::sweep48::PopModal_5425d0)(Screens());

    void* const slot = ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
        ::nfs::net::RosterOwnerPrefix::Instance());
    ::nfs::CodeAt<OneWordFn>(0x007353b0u)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRoom)),
        slot != nullptr ? At<unsigned>(slot, 0x20c) : 0u);
    ::nfs::Named<SelfFn>(&::nfs::net::Shut_79d750)(
        ::nfs::net::LobbyCore::Global());
    ::nfs::Named<SelfFn>(&::nfs::world::Advance_7617d0)(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kRoom)));

    if (At<unsigned>(Registry(), 0x13c) == 0u) return;

    if (At<unsigned>(self, 0x1168) != 0u) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(At<unsigned>(self, 0x1168));
    }
    At<unsigned>(self, 0x1168) = 0u;
    ::nfs::CodeAt<PostFourFn>(0x005985c0u)(At<void*>(self, 0x10),
                                               Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x9c6e60a4u);
    static_cast<net::RichPresence*>(net::OnceObject_793910())->SetTag(5);

    const long double stamped =
        static_cast<long double>(Global<int>(NFS_LOCATION_ADDRESS(kTicks))) * Global<float>(NFS_LOCATION_ADDRESS(kScale)) +
        NFS_OBJ(rdata_0089EF80, .field_00);
    ::nfs::Named<StoreDeadlineFn>(&::nfs::frontend::SetScaled_50d9f0)(
        Field(self, 0x1180), static_cast<float>(stamped));
    static_cast<volatile OnlineGameRoomScreen*>(self)->deadlineArmed = 1u;

}

void OnlineGameRoomScreen::SayReady() {
    void* const self = this;

    ::nfs::net::PersonaRecordCache::FinishSessionChanges(
        ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());
    unsigned char* const record = At<unsigned char*>(self, 0x54);
    static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = Offline() ? 0u : 1u;
    const bool wide = static_cast<volatile OnlineGameRoomScreen*>(self)->wideChat != 0;
    static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 0u;
    static_cast<volatile OnlineGameRoomScreen*>(self)->unk_119d = 0u;
    static_cast<volatile OnlineGameRoomScreen*>(self)->carSelectionOpen = 0u;

    if (wide) {
        char text[0x100];
        text[0] = 0;
        ::nfs::ZeroWordsBlock(text + 1, 0x3f);
        ::nfs::FillBytes(text + 0xfd, 0, 3);
        ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
            text, 0x100, Text(NFS_AT(singleStringFormat)),
            ::nfs::CodeAt<NameOfFn>(0x00586550u)(self));
        net::LobbyChat::SendChatLine(
            static_cast<net::LobbyChat*>(::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)()),
            text, reinterpret_cast<const char*>(record + 0x2a), 0, reinterpret_cast<unsigned>(self));
    } else {
        net::LobbyChat::SendChatLine(
            static_cast<net::LobbyChat*>(::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)()),
            ::nfs::CodeAt<NameOfFn>(0x00586550u)(self), nullptr, 0, reinterpret_cast<unsigned>(self));
    }

    static_cast<volatile OnlineGameRoomScreen*>(self)->wideChat = 0u;
    RebuildReadyRows();
    RelayoutAndNotify();

}

void OnlineGameRoomScreen::StageTwo(unsigned message, void* second, int mode) {
    void* const self = this;

    switch (message) {
        case 0x271f5bc6u: {
            void* const entry =
                ::nfs::CodeAt<FirstEntryFn>(0x00516a90u)(Screens());
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    At<const char*>(entry, 0x0c),
                    static_cast<volatile OnlineGameRoomScreen*>(self)->base.packageName) != 0) {
                ::nfs::CodeAt<PurgeFn>(0x00525a70u)(Screens(),
                                                    At<void*>(self, 0x10));
            }
            static_cast<volatile OnlineGameRoomScreen*>(self)->closing = 1u;
            return;
        }
        case 0x0f918baau:
            ::nfs::CodeAt<PostTenFn>(0x00598c00u)(
                At<void*>(self, 0x10), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x6a87ddedu,
                0x1a294dadu, 0xd05fc3a3u, 0x1fab5998u, 0x1fab5998u, 1,
                0xd152ed92u);
            return;
        case 0x2c03fba3u:
            static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->ResumeLobby();
            return;
        case 0x2c0e485au:
            ::nfs::CodeAt<PlainStepFn>(0x00533460u)(At<void*>(self, 0x10));
            return;
        case 0x35f8620bu:
            if (::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt1c_78bcc0)(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)()) != nullptr) {
                OnlineGameRoomScreen::PublishRaceDetails(static_cast<OnlineGameRoomScreen*>(self));
            }
            ::nfs::Named<SelfFn>(&::nfs::frontend::AnnounceFour_572ed0)(self);
            return;
        case 0x37c873afu:
            LeaveRoom();
            return;
        case 0x406415e3u:
        case 0x0c407210u:
            PickCar();
            return;
        case 0x5073ef13u:
            ChatTextScroller::StepForward(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
            return;
        case 0x72619778u:
            ::nfs::Named<StepListFn>(&::nfs::sweep48::StepList_54ad10)(self, -1);
            At<int>(self, 0x1198) = ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(
                Field(self, 0x30), static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum);
            return;
        case 0x7eabca56u: {

            const int here =
                ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(
                    Field(self, 0x30), static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum) -
                1;
            const int there = ::nfs::CodeAt<IndexOfKeyFn>(0x00513430u)(
                self, At<unsigned>(second, 0x10));
            int step = 0;
            int count = 0;
            if (here < there) {
                step = 1;
                count = there - here;
            } else if (here > there) {
                step = -1;
                count = here - there;
            } else {
                ScreenEventQueue::QueueForName(
                    reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x406415e3u,
                    static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
                return;
            }
            while (count-- > 0) {
                ::nfs::Named<StepListFn>(&::nfs::sweep48::StepList_54ad10)(self, step);
            }
            return;
        }
        case 0x911ab364u:
            AskToLeave(mode);
            return;
        case 0x911c0a4bu:
            ::nfs::CodeAt<Self5a8c50Fn>(0x005a8c50u)(Field(self, 0x30));
            RelayoutAndNotify();
            At<int>(self, 0x1198) = ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(
                Field(self, 0x30), static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum);
            return;
        case 0x9803f6e2u:
            Tick();
            return;
        case 0x9ac4d6d1u:
            At<unsigned>(self, 0x1168) = ::nfs::CodeAt<PostSixFn>(0x00598a60u)(
                At<void*>(self, 0x10), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x417b2601u,
                0x271f5bc6u, 0xd6c9aaabu);
            return;
        case 0xc3dad747u:
            if (!Settled()) return;
            static_cast<volatile OnlineGameRoomScreen*>(self)->wideChat = 1u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->refreshAfterChild = 1u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 1u;
            RelayoutAndNotify();
            ::nfs::CodeAt<AnnounceLineFn>(0x005865e0u)(
                self, 0x4162454cu, 0, Text(NFS_LOCATION_ADDRESS(kEmpty)), Text(NFS_LOCATION_ADDRESS(kEmpty)), 0x73u);
            static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = 0u;
            return;
        case 0xc519bfc0u:
            if (static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c == 0) return;
            static_cast<volatile OnlineGameRoomScreen*>(self)->refreshAfterChild = 1u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 1u;
            return;
        case 0xc519bfc3u:
            if (At<unsigned>(Registry(), 0x13c) != 0u) return;
            ::nfs::frontend::ScreenPackageStack::PushAs<RaiseFn>(
                Screens(), Text(NFS_AT(rdata_0089EF48)), nullptr, nullptr, 0);
            static_cast<volatile OnlineGameRoomScreen*>(self)->carSelectionOpen = 1u;
            SelectThree(0x0016a259u);
            return;
        case 0xc519bfc4u:
            if (!Settled()) return;
            if (::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
                    ::nfs::net::RosterOwnerPrefix::Instance()) == nullptr) {
                return;
            }
            ::nfs::net::PersonaRecordCache::BeginSessionChanges(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());
            ::nfs::CodeAt<AnnounceLineFn>(0x005865e0u)(
                self, 0x4162454cu, 0, Text(NFS_LOCATION_ADDRESS(kEmpty)),
                reinterpret_cast<const char*>(
                    ::nfs::frontend::FindOrFallback(0x53f9fd5cu)),
                0x73u);
            return;
        case 0xc98356bau:
            Poll();
            return;
        case 0xc9d30688u:
            ::nfs::net::PersonaRecordCache::FinishSessionChanges(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());
            static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = Offline() ? 0u : 1u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->wideChat = 0u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 0u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->unk_119d = 0u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->carSelectionOpen = 0u;
            RebuildReadyRows();
            RelayoutAndNotify();
            return;
        case 0xcac72e3du:
            ::nfs::CodeAt<ApplyFn>(0x005248c0u)(At<void*>(self, 0x10), 1);
            static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 0u;
            RebuildReadyRows();
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x7b3f16cdu,
                static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
            static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = 1u;
            return;
        case 0xd05fc3a3u:
            net::LobbyCore::RequestPersona(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)(),
                reinterpret_cast<const char*>(
                    static_cast<unsigned char*>(Global<void*>(NFS_LOCATION_ADDRESS(kCarried))) +
                    0x2a),
                reinterpret_cast<const char*>(Field(self, 0x160)),
                CodeAddress(0x00519cf0u), reinterpret_cast<unsigned>(self));
            At<unsigned>(self, 0x1168) =
                ::nfs::CodeAt<PostFourFn>(0x005985c0u)(
                    At<void*>(self, 0x10), Text(NFS_AT(animatingFlagName)), 0, 0xff12b5c5u);
            return;
        case 0xd9656becu:
            static_cast<volatile OnlineGameRoomScreen*>(self)->carSelectionOpen = 0u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->unk_119d = 0u;
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(At<void*>(self, 0x10)), 0xfc8c5406u, 0x001ca7c0u, 1);
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(At<void*>(self, 0x10)), 0xcd3f1d2fu, 0x001ca7c0u, 1);
            RelayoutAndNotify();
            return;
        case 0xd9feec59u:
            ChatTextScroller::StepBack(static_cast<ChatTextScroller*>(Field(self, 0xe4)));
            return;
        case 0xda5b8712u:
            SayReady();
            return;
        case 0xeced0b24u:
            OnlineGameRoomScreen::PublishRaceDetails(static_cast<OnlineGameRoomScreen*>(self));
            return;
        case 0xfa94652cu:
            RememberParticipantName(nullptr);
            return;
        case 0xfdac2d2bu:
            static_cast<volatile OnlineGameRoomScreen*>(self)->refreshAfterChild = 1u;
            static_cast<volatile OnlineGameRoomScreen*>(self)->childScreenOpen = 1u;
            ::nfs::CodeAt<SelfFn>(0x005110b0u)(Field(self, 0x30));
            static_cast<volatile OnlineGameRoomScreen*>(self)->base.field_c = 0u;
            ::nfs::CodeAt<ApplyFn>(0x005248c0u)(At<void*>(self, 0x10), 0);
            ::nfs::frontend::ScreenPackageStack::PushAs<RaiseFn>(
                Screens(), Text(NFS_AT(rdata_0089EF34)), nullptr, nullptr, 0);
            return;
        default:
            return;
    }

}

void OnlineGameRoomScreen::Notify(unsigned message, void* second, unsigned, unsigned) {
    void* const self = this;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    if (message == 0xd828e52cu) {
        RoomNameChanged();
        return;
    }

    int mode = Global<int>(NFS_LOCATION_ADDRESS(kMode));
    if (mode >= 0 && mode <= 5) {
        const unsigned pending = fields->pendingDialog;
        if (pending != 0u) {
            ::nfs::frontend::OwnedDialogSession::Dismiss(pending);
            fields->pendingDialog = 0u;
            fields->childScreenOpen = 0u;
            fields->base.field_c = 1u;
            mode = Global<int>(NFS_LOCATION_ADDRESS(kMode));
        }
    }

    if (fields->childScreenOpen == 0) {
        StageTwo(message, second, mode);
        return;
    }

    switch (message) {
        case 0x97c1b72fu:
        case 0x39480621u:
        case 0x427304a6u:
        case 0x67bfa959u:
        case 0xcac72e3du:
        case 0xc9d30688u:
        case 0xf9e94d58u:
        case 0xd9656becu:
        case 0xda5b8712u:
        case 0xfa94652cu:

            RebuildReadyRows();
            mode = Global<int>(NFS_LOCATION_ADDRESS(kMode));
            StageTwo(message, second, mode);
            return;

        case 0x37c873afu:
        case 0x271f5bc6u:
        case 0x613697d7u:
        case 0xc3dad747u:
            StageTwo(message, second, mode);
            return;

        case 0x53409360u:
            fields->childScreenOpen = 0u;
            return;

        case 0x5d1a570fu:
        case 0x8d770e25u:
            if (!Offline()) fields->base.field_c = 1u;
            fields->childScreenOpen = 0u;
            return;

        case 0x1cad26e2u:
        case 0x99c73215u:
            if (reinterpret_cast<unsigned>(::nfs::CodeAt<FirstEntryFn>(0x00516a90u)(Screens())) !=
                fields->base.field_18) {
                return;
            }
            fields->childScreenOpen = 0u;
            fields->base.field_c = 1u;
            return;

        case 0x9ac4d6d1u:
            At<unsigned>(self, 0x1168) = ::nfs::CodeAt<PostSixFn>(0x00598a60u)(
                At<void*>(self, 0x10), Text(NFS_LOCATION_ADDRESS(kEmpty)), 1, 0x417b2601u,
                0x271f5bc6u, 0xd6c9aaabu);
            return;

        case 0xc98356bau:

            if (fields->refreshAfterChild != 0) {
                void* const child = fields->rows.selectedRow;
                if (child != nullptr) {
                    ::nfs::CodeAt<AnnounceFn>(0x00586760u)(child, 0x7ab5521au);
                }
                fields->refreshAfterChild = 0u;
            }
            Poll();
            return;

        default:
            return;
    }

}

}
