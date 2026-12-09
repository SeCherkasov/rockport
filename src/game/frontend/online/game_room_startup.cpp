#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/reporting_runtime.h"
#include "game/frontend/widgets/chat_text_scroller.h"
#include "game/net/sessions/session_settings.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/thread/cooperative_timers.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/manager/manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/game_room_screen_detail.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void NFS_THISCALL BuildScrollTextRows_5379d0(void* self);
void NFS_THISCALL Push_56e300(void* self, void* value);
void NFS_THISCALL Reset_79dec0(void* self);
void NFS_THISCALL SetIfZero_7412a0(void* self);
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index);
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);
}
namespace nfs::net {
void NFS_THISCALL PublishLocked_799fe0(void* self);
void NFS_THISCALL StorePairIfLive_78c180(void* self, unsigned first, unsigned second);
void NFS_THISCALL StorePair_78bad0(void* self, unsigned first, unsigned second);
void NFS_THISCALL TearDownPeerSession_79e610(void* self, int full);
}
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}
namespace nfs::str {
int Compare(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
void* NFS_THISCALL SetCallbacks_790970(void* self, void* callback, void* context);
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


using SingletonFn = void*();

using TearDownFn = void NFS_THISCALL(void* self, int full);

using SetIfZeroFn = void NFS_THISCALL(void* self);

using StorePairIfLiveFn = void NFS_THISCALL(void* self, unsigned first,
                                            unsigned second);


using CopyFn = char*(char* destination, const char* source);
using CompareFn = int(const char* left, const char* right);

using RecordAtFn = void* NFS_THISCALL(void* self, int index);


using BuildRowsFn = void NFS_THISCALL(void* self);

using FormatFn = int(char* destination, int size, const char* format, ...);

using HashFn = unsigned(const char* text);

using FindEntryFn = void* NFS_THISCALL(void* self, const void* key);

using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

using SetCallbacksFn = void* NFS_THISCALL(void* self, void* callback,
                                          void* context);

using PublishScfFn = NFS_THISCALL void (void* /*self*/);

using DropMessageFn = void(void* message);

using SlotFn = void* NFS_THISCALL(void* self);


using PushFn = void NFS_THISCALL(void* self, void* value);


using PostRestFn = unsigned(void* a, void* b, void* c, void* d, ...);

using PostChoiceFn = void(void* screen, const char* text, int first,
                          unsigned second, unsigned third, unsigned fourth,
                          unsigned format, ...);

using SessionStepFn = void NFS_THISCALL(void* self);



using StorePairFn = void NFS_THISCALL(void* self, unsigned first,
                                      unsigned second);

using PostFn = void*(void* screen, unsigned key, const char* format, ...);

using PublishFn = void*(void* screen, unsigned key, unsigned value);

using RingPositionFn = unsigned NFS_THISCALL(const void* self,
                                             const void* node);

using ElementAtFn = void* NFS_THISCALL(void* self, int position);

using AnnounceEntryFn = void NFS_THISCALL(void* self, void* first,
                                          void* second, void* third);

using RegisterFn = void NFS_THISCALL(void* self);

using OwnerOfScreenFn = unsigned();


void* OwnerOfName(const char* name, void* volatile* scratch) {
    if (name == nullptr) {
        return nullptr;
    }
    void* const wrapper = Global<void*>(NFS_AT(publishedFrontendController));
    *scratch = wrapper;
    if (::nfs::TextLength(name) == 0u) {
        return nullptr;
    }

    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }

    void* const root = At<void*>(wrapper, 0);
    void* const found = static_cast<FEngine*>(root)->activePackages.FindByName(name);
    if (found != nullptr) {
        return found;
    }
    return static_cast<FEngine*>(At<void*>(*scratch, 0))->FindIdlePackage(name);
}

void* WidgetOfKey(void* self, unsigned key, void* volatile* scratch) {
    void* const owner = OwnerOfName(At<const char*>(self, 0x10), scratch);
    if (owner == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}

void MarkWidgetSubtrees(void* self, unsigned key, void* volatile* scratch) {
    void* const entry = WidgetOfKey(self, key, scratch);
    if (entry == nullptr) {
        return;
    }

    At<unsigned>(entry, 0x1c) |= 0x02400001u;
    if (At<int>(entry, 0x18) != 5) {
        return;
    }

    void* node = At<void*>(entry, 0x64);
    int count = At<int>(entry, 0x60);
    if (count <= 0) {
        return;
    }
    do {
        FEObject::HideTree(reinterpret_cast<FEObject*>(node));
        node = At<void*>(node, 0x4);
        --count;
    } while (count != 0);
}

}

void OnlineGameRoomScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    void* const self = screen;

    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(screen);
    screen->base.Initialize(*state.setup);
    state.credits = 1;

    fields->base.table = NFS_AT(rdata_0089EC68, 0x10);
    static_cast<volatile OnlineGameRoomScreen*>(self)->unk_2c = 0u;
    screen->rows.Initialize(fields->base.packageName,
        Text(NFS_AT(rdata_0089E96C)), Text(NFS_AT(rdata_0089E960)), 1, 1, 0, 1);
    state.credits = 2;
    ChatTextScroller::Construct(
        reinterpret_cast<ChatTextScroller*>(static_cast<unsigned char*>(self) + 0xe4),
        static_cast<volatile OnlineGameRoomScreen*>(self)->base.packageName);

    ::nfs::StoreWord(self, 0x1168, 0u);
    fields->pendingDialog = 0u;
    fields->childScreenOpen = 0u;
    fields->refreshAfterChild = 0u;

    fields->deadline = static_cast<int>(
        static_cast<long double>(Global<const int>(NFS_AT(publishedWallClockTicks))) *
            Global<const float>(NFS_AT(sharedQuarterMillisecond)) *
            Global<const float>(NFS_AT(sharedFloat4000)) +
        Global<const float>(NFS_AT(sharedGeneralHalf)));

    fields->deadlineArmed = 0u;
    fields->wideChat = 0u;
    At<unsigned>(self, 0x1188) = 0u;
    fields->localSessionFlag = 0u;
    fields->readyByte = 0u;
    fields->selectionIndex = 0u;
    fields->carSelectionOpen = 0u;
    fields->unk_119d = 0u;
    fields->selectedOwnName = 0u;
    fields->unk_119f = 1u;
    fields->unk_11a0 = 0u;
    fields->settingsDirty = 0u;
    fields->unk_11a2 = 0u;
    fields->closing = 0u;
    fields->unk_11a4 = 0u;
    fields->unk_11a5 = 0u;
    fields->roomNameChanged = 0u;
    fields->peerLeft = 0u;
    fields->carRequestPending = 0u;

    NFS_OBJ(bss_0091CA85) = 0u;
    Global<unsigned char>(NFS_AT(data_008F32FC)) = 1u;
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1u;
    Global<int>(NFS_AT(data_008F32BC)) = -1;

    fields->unk_11ac = 0u;
    fields->unk_11b0 = 0u;
    fields->unk_11b4 = 0u;
    fields->unk_11b8 = 0u;
    fields->unk_11bc = 0u;

    screen->InitializeRoomRecords(state.setup);
    screen->ConnectRoomServices(state.setup);
    state.credits = 0;

}

void OnlineGameRoomScreen::InitializeRoomRecords(void* volatile* scratch) {
    void* const self = this;
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    if (static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) != 1) {
        if (At<unsigned char>(::nfs::net::LobbyCore::Global(), 0x71) !=
            0u) {
            ::nfs::Named<TearDownFn>(&::nfs::net::TearDownPeerSession_79e610)(
                ::nfs::net::LobbyCore::Global(), 1);
        }
        ::nfs::Named<SetIfZeroFn>(&::nfs::frontend::SetIfZero_7412a0)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
    }

    ::nfs::Named<StorePairIfLiveFn>(&::nfs::net::StorePairIfLive_78c180)(
        ::nfs::net::ReportingRuntime::Global(), CodeAddress(0x005394b0u),
        reinterpret_cast<unsigned>(self));

    fields->localSessionFlag =
        At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x173);

    void* volatile* const table = reinterpret_cast<void* volatile*>(NFS_AT(bss_0091C1AC));
    volatile unsigned char* const liveFlags = ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_0091C22C));
    volatile unsigned char* const usedFlags = ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_0091C24C));
    for (int index = 0; index < 0x20; ++index) {
        void* const record = ::nfs::memory::runtime::Allocate(0x20u);
        table[index] = record;
        At<unsigned>(record, 0x00) = 0u;
        At<unsigned>(record, 0x04) = 0u;
        At<unsigned>(record, 0x08) = 0u;
        At<unsigned>(record, 0x0c) = 0u;
        At<unsigned>(record, 0x10) = 0u;
        At<unsigned>(record, 0x14) = 0u;
        At<unsigned>(record, 0x18) = 0u;
        At<unsigned>(record, 0x1c) = 0u;
        liveFlags[index] = 0u;
        usedFlags[index] = 0u;
    }

    void* const lobbySettings = NFS_OBJ(bss_0091CF90, .field_00);
    char* const firstRecord = static_cast<char*>(table[0]);
    usedFlags[0] = 1u;
    Global<int>(NFS_AT(bss_0091C1A8)) = 1;
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        firstRecord,
        ::nfs::frontend::SelectedIdentityStorage(
            static_cast<unsigned char*>(lobbySettings) + 0x134));

    fields->profileRecordValue = At<unsigned>(
        ::nfs::Named<RecordAtFn>(&::nfs::frontend::RecordAt_56dbe0)(NFS_OBJ(bss_0091CF90, .field_00), 0xb),
        0x10);
    fields->previewRide = CarViewer::PendingRide();

    fields->chatInput = WidgetOfKey(self, 0x4162454cu, scratch);
    ::nfs::Named<BuildRowsFn>(&::nfs::frontend::BuildScrollTextRows_5379d0)(self);

    int counter = 0;
    do {
        ++counter;

        char text[0x20];
        ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(text, 0x20, Text(NFS_AT(rdata_0089DD60)),
                                             counter);
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);

        void* const widget = WidgetOfKey(self, key, scratch);
        if (widget != nullptr) {
            void* const entry = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(0x0016a259u));
            if (entry != nullptr) {
                static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
                At<unsigned>(entry, 0x10) = 0u;
            }
        }
    } while (counter < 4);

    RebuildStatusRows();

}
void OnlineGameRoomScreen::ConnectRoomServices(void* volatile* scratch) {
    void* const self = this;
    auto* const fields = static_cast<volatile OnlineGameRoomScreen*>(this);
    void* const session = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)();
    ::nfs::Named<SetCallbacksFn>(&::nfs::sweep13::SetCallbacks_790970)(
        session, reinterpret_cast<void*>(&game_room_entries::SessionCallback), self);
    ::nfs::net::PersonaRecordCache::FinishSessionChanges(nullptr);

    void* const world = NFS_OBJ(bss_0091CF90, .field_00);
    unsigned char* const lobby = static_cast<unsigned char*>(world) + 0x134;
    if (At<void*>(world, 0x13c) == nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(static_cast<volatile OnlineGameRoomScreen*>(self)->dialog);
        At<unsigned>(self, 0x1168) = 0u;

        if (::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt1c_78bcc0)(session) == nullptr) {
            const int sent = LobbyGameSessions::SendRoomCreate(
                static_cast<LobbyGameSessions*>(session),
                ::nfs::frontend::SelectedIdentityStorage(
                    static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) +
                    0x134),
                reinterpret_cast<void*>(&OnlineGameRoomScreen::HandleRoomCreationResult), self);
            if (sent > 0) {
                ::nfs::Named<PushFn>(&::nfs::frontend::Push_56e300)(lobby,
                                                   reinterpret_cast<void*>(3u));
                At<unsigned>(self, 0x1168) = ::nfs::CodeAt<PostRestFn>(
                    0x00598590u)(
                    At<void*>(self, 0x10), const_cast<char*>(Text(NFS_AT(sharedZeroSentinel))),
                    reinterpret_cast<void*>(1u),
                    reinterpret_cast<void*>(
                        ::nfs::frontend::FindOrFallback(
                            0xcc6c959fu)),
                    0xcc6c959fu);
            } else {
                ::nfs::CodeAt<PostChoiceFn>(0x00598970u)(
                    At<void*>(self, 0x10), Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
                    0xd828e52cu, 0xd828e52cu,
                    ::nfs::frontend::FindOrFallback(0xab13cae4u),
                    0xab13cae4u);
            }
        } else {
            ::nfs::Named<SessionStepFn>(&::nfs::frontend::Reset_79dec0)(session);
            ::nfs::Named<SessionStepFn>(&::nfs::net::PublishLocked_799fe0)(session);
        }
    } else {
        MarkWidgetSubtrees(self, 0x69593a1du, scratch);
        MarkWidgetSubtrees(self, 0x9347e41cu, scratch);
        OnlineGameRoomScreen::PublishRaceDetails(static_cast<OnlineGameRoomScreen*>(self));
    }

    ::nfs::Named<StorePairFn>(&::nfs::net::StorePair_78bad0)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(),
        reinterpret_cast<unsigned>(static_cast<unsigned char*>(self) + 0xe4),
        CodeAddress(0x00522f50u));
    ::nfs::frontend::FormatPackageText(At<void*>(self, 0x10), 0x4162454cu,
                                           Text(NFS_AT(sharedZeroSentinel)));

    if (fields->childScreenOpen == 0u) {
        void* const record = static_cast<volatile OnlineGameRoomScreen*>(self)->rows.selectedDatum;
        bool sameLobby = false;
        if (record != nullptr) {
            sameLobby = ::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                            static_cast<const char*>(record) + 0x2a,
                            ::nfs::frontend::SelectedIdentityStorage(
                                static_cast<unsigned char*>(
                                    NFS_OBJ(bss_0091CF90, .field_00)) +
                                0x134)) == 0;
        }
        ::nfs::CodeAt<PublishFn>(0x00525220u)(
            At<void*>(self, 0x10), 0x478f18d7u,
            sameLobby ? 0x36282214u : 0x552094e0u);
    }

    Global<int>(NFS_AT(bss_0091CA98)) = fields->localSessionFlag != 0u ? 1 : 0;

    for (int index = static_cast<int>(
             ::nfs::Named<RingPositionFn>(&::nfs::stl::RingPositionOf)(
                 static_cast<unsigned char*>(
                     ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)()) + 0x10,
                 nullptr)) -
             1;
         index >= 0; --index) {
        void* const entry = ::nfs::CodeAt<ElementAtFn>(0x00790370u)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), index);
        ::nfs::CodeAt<AnnounceEntryFn>(0x00798380u)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(),
            static_cast<unsigned char*>(entry) + 0xc, At<void*>(entry, 0x8),
            reinterpret_cast<void*>(1u));
    }

    if (static_cast<volatile int&>(::nfs::frontend::OnlineContactUiState::InvitationMode()) == 2) {
        auto* const invitation = ::nfs::net::ChallengeReplies::ActiveLobbyInvitation();
        ::nfs::net::ChallengeReplies::DeclineInvitation(invitation, 0);
        ::nfs::frontend::session_status::SetBit(2, 0);
        static_cast<volatile int&>(::nfs::frontend::OnlineContactUiState::InvitationMode()) = 0;
    }
    ::nfs::frontend::session_status::SetBit(1, 0);

    fields->rows.inputMessage = 0x0c407210u;
    fields->rows.unk_ac = 1u;
    NFS_OBJ(bss_0091CA78) = self;
    FEPlayerCarDB::SelectShownCar();

    ::nfs::thread::CooperativeTimers::Register(
        reinterpret_cast<::nfs::thread::CooperativeTimers::Callback*>(CodeAddress(0x0054af60u)),
        0, 0u, 0u);

    MarkWidgetSubtrees(self, 0x28462c80u, scratch);
    MarkWidgetSubtrees(self, 0xb51549b8u, scratch);

    Global<int>(NFS_AT(data_008F32BC)) = -1;
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1u;
    At<unsigned char>(
        reinterpret_cast<void*>(::nfs::CodeAt<OwnerOfScreenFn>(0x007a1fa0u)()),
        0x58) = 0u;

    if (At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x13c) != nullptr &&
        ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt1c_78bcc0)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)()) != nullptr) {
        void* const slot = ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt1c_78bcc0)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());

        unsigned char descriptor[0x31];
        ::nfs::net::SessionSettings::ConstructNamed(
            descriptor, 1u, static_cast<const char*>(slot) + 0x28);
        descriptor[0x30] = 1u;

        ::nfs::net::RegistryRuntimePrefix::SendRoomSearch(
            static_cast<::nfs::net::RegistryRuntimePrefix*>(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)()), descriptor,
            CodeAddress<void*>(0x00522680u), self);
    }

}
}
