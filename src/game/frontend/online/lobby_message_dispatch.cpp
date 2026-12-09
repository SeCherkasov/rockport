#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/online_player_summary.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/copy.h"
#include "game/frontend/online/lobby_chat_dialog.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
char* NFS_THISCALL GetEditedString_586550(void* self);;
using GetEditedString_586550Fn = char* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);;
using ConcatFn = char*(char* dst, const char* head, const char* tail);;
}  // namespace nfs::str
namespace nfs::sweep14 {
unsigned NFS_THISCALL DecrementFloor_524520(void* self);;
using DecrementFloor_524520Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::sweep14

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL PublishMessageWindow_524390(void* self);
void NFS_THISCALL Send_54d480(void* self, const char* text);
void NFS_THISCALL StepListPointer_5a5540(void* self);
void* BuildRecordSummary_513bc0(void* destination, void* record);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void DropCallback_837090(void* stream);
void NFS_THISCALL AppendFirstMessageBody_540f90(void* self);
}  // namespace nfs::net
namespace nfs::sweep52 {
}  // namespace nfs::sweep52



// 0x00557E20, 1126 bytes, thiscall, `ret 0x10` -- `this` in ecx (0x00557E37,
// `mov ebx,ecx`) and four words on the stack, of which only the first, the
// message key, is read.
//
// It is the message handler of the online lobby screen: a chain of compares
// on the key, twelve of them answered and everything else dropped. Two of the
// twelve build a line of text in a 0x100-byte frame buffer, and one of those
// two is worth reading twice -- 0x005581FD appends the player's name into the
// buffer and 0x0055820D clears the whole of it again, so that first append
// never reaches anyone. It is written out here as the original wrote it.
//
// The 0x406415E3 leaf is a throttle: it does nothing until three quarters of
// a second have gone by since the stamp at 0x0091D4A8. The compare is
// `test ah,0x5` with `jnp`, so of the four coprocessor answers only "less"
// leaves through the jump -- "greater", "equal" and "unordered" all fall into
// the body. That is `!(elapsed < 0.75f)`, which is why the elapsed value is
// carried at the coprocessor's own width: the original never rounds it.

namespace nfs::frontend {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace {
// 54C8C8 and 5581A5 copy 0x9F words, then use fields of that same record.
// The copy stops after the long text; the final four bytes remain outside it.
struct OnlinePlayerSummaryStorage {
    uint32_t rosterEntry;
    uint32_t rosterMatch;
    copy::Bss_0091C348 fields_08;
    uint32_t field_18;
    uint32_t field_1C;
    copy::Bss_0091C360 fields_20;
    uint32_t field_28;
    uint32_t field_2C;
    uint32_t field_30;
    copy::Bss_0091C374 fields_34;
    copy::Bss_0091C37C fields_3C;
    copy::Bss_0091C388 fields_48;
    copy::Bss_0091C390 fields_50;
    NfsPtr record;
    copy::Bss_0091C39C text;
    copy::Bss_0091C5BF trailingByte;
};
static_assert(alignof(OnlinePlayerSummaryStorage) == 4);
static_assert(sizeof(OnlinePlayerSummaryStorage) == 0x280);
static_assert(offsetof(OnlinePlayerSummaryStorage, rosterEntry) == 0x00);
static_assert(offsetof(OnlinePlayerSummaryStorage, rosterMatch) == 0x04);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_08) == 0x08);
static_assert(offsetof(OnlinePlayerSummaryStorage, field_18) == 0x18);
static_assert(offsetof(OnlinePlayerSummaryStorage, field_1C) == 0x1c);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_20) == 0x20);
static_assert(offsetof(OnlinePlayerSummaryStorage, field_28) == 0x28);
static_assert(offsetof(OnlinePlayerSummaryStorage, field_2C) == 0x2c);
static_assert(offsetof(OnlinePlayerSummaryStorage, field_30) == 0x30);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_34) == 0x34);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_3C) == 0x3c);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_48) == 0x48);
static_assert(offsetof(OnlinePlayerSummaryStorage, fields_50) == 0x50);
static_assert(offsetof(OnlinePlayerSummaryStorage, record) == 0x58);
static_assert(offsetof(OnlinePlayerSummaryStorage, text) == 0x5c);
static_assert(offsetof(OnlinePlayerSummaryStorage, text) +
                  offsetof(copy::Bss_0091C39C, text_120) +
                  sizeof(copy::Bss_0091C39C::text_120) ==
              kOnlinePlayerSummaryBytes);
static_assert(offsetof(OnlinePlayerSummaryStorage, trailingByte) == 0x27f);
[[gnu::used]] alignas(16) constinit OnlinePlayerSummaryStorage NFS_COPY_NAME(onlinePlayerSummaryStorage) = {};
NFS_COPY_ALIAS(online_player_summary_image, onlinePlayerSummaryStorage, 0x00);
NFS_COPY_ALIAS(online_player_summary_roster_match, onlinePlayerSummaryStorage, 0x04);
NFS_COPY_ALIAS(online_player_summary_fields_08, onlinePlayerSummaryStorage, 0x08);
NFS_COPY_ALIAS(online_player_summary_field_18, onlinePlayerSummaryStorage, 0x18);
NFS_COPY_ALIAS(online_player_summary_field_1c, onlinePlayerSummaryStorage, 0x1c);
NFS_COPY_ALIAS(online_player_summary_fields_20, onlinePlayerSummaryStorage, 0x20);
NFS_COPY_ALIAS(online_player_summary_field_28, onlinePlayerSummaryStorage, 0x28);
NFS_COPY_ALIAS(online_player_summary_field_2c, onlinePlayerSummaryStorage, 0x2c);
NFS_COPY_ALIAS(online_player_summary_field_30, onlinePlayerSummaryStorage, 0x30);
NFS_COPY_ALIAS(online_player_summary_fields_34, onlinePlayerSummaryStorage, 0x34);
NFS_COPY_ALIAS(online_player_summary_fields_3c, onlinePlayerSummaryStorage, 0x3c);
NFS_COPY_ALIAS(online_player_summary_fields_48, onlinePlayerSummaryStorage, 0x48);
NFS_COPY_ALIAS(online_player_summary_fields_50, onlinePlayerSummaryStorage, 0x50);
NFS_COPY_ALIAS(online_player_summary_record, onlinePlayerSummaryStorage, 0x58);
NFS_COPY_ALIAS(online_player_summary_text, onlinePlayerSummaryStorage, 0x5c);
NFS_COPY_ALIAS(online_player_summary_trailing_byte, onlinePlayerSummaryStorage, 0x27f);
}  // namespace
#endif

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00524500 and 0x00524520: five-byte fronts on 0x00524390. thiscall, bare
// `ret`, nothing on the stack. Both replaced, hence CodeAt.
using StepFn = unsigned NFS_THISCALL (void* self);

// 0x00524390: the step itself. thiscall, bare `ret`.
using AdvanceFn = void NFS_THISCALL(void* self);

// 0x0056BC10: the string a hash names. cdecl, bare `ret`. Replaced by
// nfs::frontend::FindOrFallback, hence CodeAt.

// 0x005865E0: post the dialogue the first word names. thiscall, `ret 0x14`.
using DialogueFn = void NFS_THISCALL(void* self, unsigned key, unsigned flag,
                                     const char* title, const char* body,
                                     unsigned width);

// 0x0078C730: the singleton at 0x009B4C08. cdecl, bare `ret`, no arguments.
// Replaced by nfs::frontend::SingletonAt9b4c08, hence CodeAt.
using SingletonFn = void*();

// 0x00837090: drop the pending request. cdecl, bare `ret`, one word.
using DropFn = void(void* target);

// 0x005A5540 and 0x00589900: the two sub-objects settle themselves. thiscall,
// bare `ret`, nothing on the stack.
using SettleFn = void NFS_THISCALL(void* self);

// 0x00460C70 bStrCpy and 0x00460ED0 bStrCat, cdecl with a bare `ret`; both
// replaced, hence CodeAt. bStrCat reads three words -- destination, head,
// tail -- and the first two are the same buffer at every site here.
using CopyFn = void(char* destination, const char* source);
using ConcatFn = char* (char* destination, const char* head, const char* tail);

// 0x005257F0: open the named screen. thiscall, `ret 0x10`.
using OpenFn = void NFS_THISCALL(void* self, const char* file, unsigned first,
                                 unsigned mode, unsigned last);

// 0x00516B90: is that screen the one on top. thiscall, `ret 0x4`, and the
// answer is a byte. Replaced by nfs::frontend::..., hence CodeAt.
using OnTopFn = bool NFS_THISCALL(void* self, void* screen);

// 0x005258B0: close the top screen. thiscall, `ret 0x4`.
using CloseFn = void NFS_THISCALL(void* self, unsigned flag);


// 0x00837530: may that record be entered. cdecl, bare `ret`, one word.
// The old unsigned reply was only compared with zero; retain that bit test.

// 0x00540F90: enter it. thiscall, bare `ret`, nothing on the stack.
using EnterFn = void NFS_THISCALL(void* self);

// 0x00516AF0: the screen a name stands for. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.


// 0x00515E20: format into a buffer; the size it is handed is not looked at.
// cdecl, bare `ret`, variadic. Replaced by nfs::str::FormatIgnoringSize.
using FormatFn = int (char* destination, unsigned size, const char* format,
                      ...);

// 0x00598BB0: post a message carrying a string, ten named words wide. cdecl,
// bare `ret`.
using PostFn = void(const char* file, const char* empty, unsigned one,
                    unsigned group, unsigned key, unsigned kind, int first,
                    int second, unsigned flag, const char* text);

// 0x00513BC0: build the 0x27C-byte summary of a record. cdecl, bare `ret`.
// Replaced by nfs::frontend::BuildRecordSummary_513bc0, hence CodeAt.
using SummaryFn = void*(void* destination, void* record);

// 0x00572E80: cdecl, bare `ret`, two words.

// 0x00586550: the player's name. thiscall, bare `ret`, nothing on the stack.
using NameOfFn = const char* NFS_THISCALL(void* self);

// 0x0056E340: the name of the record at 0x0091CF90 + 0x134. thiscall, bare
// `ret`. Replaced, hence CodeAt.


// 0x0054D480: and tell the rest of the screen who said it. thiscall,
// `ret 0x4`.
using AnnounceFn = void NFS_THISCALL(void* self, const char* name);

char* const kName = &reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0];
const char* const kEmpty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
const char* const kFriendDialogue = reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName));

}  // namespace

void NFS_THISCALL LobbyChatDialog::HandleMessage(
    LobbyChatDialog* receiver, unsigned key, unsigned, unsigned, unsigned) {
    void* const self = receiver;
    auto* const obj = receiver;
    switch (key) {
    case 0x72619778u:
        // 0x00557E73: ecx still carries `this` -- the compares above never
        // touched it.
        ::nfs::CodeAt<StepFn>(0x00524500u)(self);
        return;

    case 0x406415e3u: {
        // 0x00557E81: three quarters of a second since the stamp, measured at
        // the coprocessor's own width. The tick is a quarter of a millisecond:
        // `fmul ds:0x890984` at 0x00557E94 is 0.00025, not 0.001.
        const int ticks = static_cast<int>(Global<unsigned>(NFS_AT(publishedWallClockTicks)) -
                                           Global<unsigned>(NFS_AT(bss_0091D4A8)));
        const long double elapsed =
            static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond);
        if (elapsed < 0.75f) {
            return;
        }
        ::nfs::CodeAt<DialogueFn>(0x005865e0u)(
            self, 0x6d851451u, 0u, kEmpty,
            ::nfs::frontend::language::LookupText(0x9a2e5f7bu), 0x74u);
        return;
    }

    case 0x911ab364u:
        receiver->CancelPendingSelection();
        return;

    case 0x9803f6e2u:
        receiver->SettleNavigation();
        return;

    case 0x911c0a4bu: {
        // 0x00557F8A: the countdown never goes below twelve.
        const int left = At<int>(self, 0x1164);
        if (left > 12) {
            At<int>(self, 0x1164) = left - 1;
        }
        ::nfs::Named<AdvanceFn>(&::nfs::frontend::PublishMessageWindow_524390)(self);
        return;
    }

    case 0x35f8620bu:
        ::nfs::Named<AdvanceFn>(&::nfs::frontend::PublishMessageWindow_524390)(self);
        return;

    case 0xc519bfc3u:
        // 0x00557FAC: the feedback screen remembers which screen to come back
        // to in the buffer at 0x0091CAAC.
        ::nfs::CodeAt<CopyFn>(0x00460c70u)(
            &reinterpret_cast<::nfs::copy::Bss_0091CAAC*>(NFS_AT(bss_0091CAAC))->text[0],
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E234)));
        ::nfs::frontend::ScreenPackageStack::PushAs<OpenFn>(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089ECE8)), 0u, 0u, 0u);
        return;

    case 0xc98356bau:
        receiver->EnterNamedRecord();
        return;

    case 0xc519bfc4u: {
        // 0x0055807B: the friend dialogue, either raised on its own or asked
        // for by a message carrying the name.
        if (NFS_OBJ(bss_0091C35C) != 0) {
            auto* const list = ScreenPackageStack::Current();
            auto* const screen = ScreenPackageStack::FindPackage(list, kFriendDialogue);
            ScreenEventQueue::QueueForPackage(list, reinterpret_cast<void*>(0xau), screen, -1, 0);
            return;
        }

        char text[0x100];
        ::nfs::ZeroWordsBlock(text, 0x40u);
        ::nfs::CodeAt<FormatFn>(0x00515e20u)(
            text, 0x100u, ::nfs::frontend::language::LookupText(0x8d0a8371u),
            kName);
        ::nfs::CodeAt<PostFn>(0x00598bb0u)(kFriendDialogue, kEmpty, 1u,
                                               0x70e01038u, 0x417b25e4u, 8u,
                                               -1, -1, 1u, text);
        return;
    }

    case 0xc9d30688u:
        // 0x00558114: two lines, both about the screen at this+0x10.
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x911ab364u,
            static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xe1fde1d1u,
            static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
        return;

    case 0xe1fde1d1u: {
        // 0x00558165: refresh the block at 0x0091C340 out of the record the
        // name stands on, and put the dialogue up.
        void* const owner = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
        if (At<int>(owner, 0xfc) == 1) {
            void* const holder = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
            void* const record =
                ::nfs::net::SessionRecordLookup::FindByKey(holder, kName);
            if (record != nullptr) {
                unsigned char summary[kOnlinePlayerSummaryBytes];
                void* const built =
                    ::nfs::Named<SummaryFn>(&::nfs::frontend::BuildRecordSummary_513bc0)(summary, record);
                PublishOnlinePlayerSummary(built);
            }
            ::nfs::net::DocumentPendingEntries::Purge(
                static_cast<::nfs::net::DocumentPendingEntries*>(
                    static_cast<void*>(NFS_OBJ(bss_0091C398))), 1);
            ::nfs::frontend::session_status::SetBit(0u, 0u);
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
        }
        obj->field_31 = 1;
        return;
    }

    case 0xda5b8712u: {
        // 0x005581D8: the line the screen shows when the local player says
        // something. The first append at 0x005581FD is undone by the clear at
        // 0x0055820D two instructions later; both are the original's.
        char text[0x100];
        ::nfs::ZeroWordsBlock(text, 0x40u);
        ::nfs::Named<::nfs::str::ConcatFn>(&::nfs::str::Concat)(
            text, text, ::nfs::Named<::nfs::frontend::GetEditedString_586550Fn>(&::nfs::frontend::GetEditedString_586550)(self));

        ::nfs::ZeroWordsBlock(text, 0x40u);
        ::nfs::Named<::nfs::str::ConcatFn>(&::nfs::str::Concat)(
            text, text,
            ::nfs::frontend::SelectedIdentityStorage(
                static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) +
                0x134));
        ::nfs::Named<::nfs::str::ConcatFn>(&::nfs::str::Concat)(
            text, text, reinterpret_cast<const char*>(NFS_AT(chatArrowText)));
        ::nfs::Named<::nfs::str::ConcatFn>(&::nfs::str::Concat)(
            text, text, ::nfs::Named<::nfs::frontend::GetEditedString_586550Fn>(&::nfs::frontend::GetEditedString_586550)(self));

        LobbyChatDialog::AppendWrappedMessage(receiver, text);
        ::nfs::Named<AnnounceFn>(&::nfs::frontend::Send_54d480)(
            self, ::nfs::CodeAt<NameOfFn>(0x00586550u)(self));
        obj->field_40 = 0;
        return;
    }

    default:
        return;
    }
}

void LobbyChatDialog::CancelPendingSelection() {
    void* const self = this;
    auto* const obj = this;
    // 0x00557ED7: give the pending request back before moving on.
    if (obj->field_136c != 0) {
        void* const owner = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
        ::nfs::Named<DropFn>(&::nfs::net::DropCallback_837090)(At<void*>(owner, 0xf8));
        obj->field_136c = 0;
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0x47ff4e7cu, 0xde6eff34u, 1u);
    return;
}

void LobbyChatDialog::SettleNavigation() {
    void* const self = this;
    auto* const obj = this;
    // 0x00557F2F: both sub-objects settle, and the word they leave at
    // this+0x150 says which way the screen goes.
    ::nfs::Named<SettleFn>(&::nfs::frontend::StepListPointer_5a5540)(
        static_cast<unsigned char*>(self) + 0x44);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(static_cast<unsigned char*>(self) + 0xf8)->UpdatePointer();

    const int state = obj->field_150;
    if (state > 1) {
        if (state != 10000) {
            return;
        }
        ::nfs::Named<::nfs::sweep14::DecrementFloor_524520Fn>(&::nfs::sweep14::DecrementFloor_524520)(self);
        return;
    }
    if (state == 1) {
        ::nfs::Named<::nfs::sweep14::DecrementFloor_524520Fn>(&::nfs::sweep14::DecrementFloor_524520)(self);
        return;
    }
    if (state == -10000 || state == -1) {
        ::nfs::CodeAt<StepFn>(0x00524500u)(self);
    }
    return;
}

void LobbyChatDialog::EnterNamedRecord() {
    void* const self = this;
    auto* const obj = this;
    // 0x00558004: close our own dialogue if it is still on top, then go
    // into the entry the name at 0x0091C39C stands for.
    if (obj->field_31 != 0) {
        void* const list = NFS_OBJ(publishedFrontendController);
        if (::nfs::CodeAt<OnTopFn>(0x00516b90u)(list,
                                            At<void*>(self, 0x10))) {
            ::nfs::frontend::ScreenPackageStack::PopAs<CloseFn>(NFS_OBJ(publishedFrontendController),
                                            1u);
            obj->field_31 = 0;
        }
    }

    void* const owner = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
    if (At<int>(owner, 0xfc) != 1) {
        return;
    }
    void* const holder = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
    void* const record =
        ::nfs::net::SessionRecordLookup::FindByKey(holder, kName);
    if (record == nullptr) {
        return;
    }
    if (::nfs::net::DocumentPendingEntries::CountUnread(
            static_cast<::nfs::net::DocumentPendingEntries*>(record)) == 0) {
        return;
    }
    ::nfs::Named<EnterFn>(&::nfs::net::AppendFirstMessageBody_540f90)(self);
    return;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00557e20, nfs::frontend::LobbyChatDialog::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x00557e20, nfs::frontend::LobbyChatDialog::HandleMessage);
