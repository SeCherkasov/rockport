#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/online_player_summary.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/lobby_chat_dialog.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* BuildRecordSummary_513bc0(void* destination, void* record);
void* FindKeyed_585b50(unsigned key);
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
void* NFS_THISCALL ConstructSliderRow_592170(void* self, const char* screen, const char* label, const char* sliderName, unsigned char end, unsigned char hasHandle, unsigned char first, unsigned char second);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL AppendFirstMessageBody_540e30(void* self);
}  // namespace nfs::net



// 0x0054D270, 491 bytes, thiscall, `ret 0x4` -- `this` in ecx (0x0054D294,
// `mov ebp,ecx`), the owner on the stack, and `this` back in eax. The one
// caller is 0x00557DC0, LobbyChatDialog::Create.
//
// The base screen goes up, the vtable 0x0089E2B8 goes in, and two widgets
// are built in place: the slider row at +0x44 over "scroll_area" with "junk"
// for its label, and the scroll bar at +0xF8 over "scrollbar".
//
// The object the dialog reads from is the one behind 0x6D851451 in the
// package of the screen name, and only when its +0x18 reads 2. Every step is
// guarded, and a miss leaves a nought which the original then dereferences
// all the same at 0x0054D32F -- that store and the read of [eax+0x24] stand
// here as they stand there, with a barrier so the compiler cannot fold the
// branch the nought came out of.
//
// 0x0054D36F clears 0x400 words from +0x154 -- one `rep stos DWORD`, so the
// word form -- and 0x0054D3E6 copies 0x9F words of the record summary into
// the block at 0x0091C340.
//
// The summary is asked for twice over: 0x0078C790 answers what the level
// allows, and a nought there sends the request through 0x00839770 first and
// asks again. 0x0078C730 takes nothing and the word beneath it belongs to
// 0x0078C790, which is why the original pushes 0x0091C39C once for the two
// of them.
//
// The last word decides which of the two tails runs: something left to read
// (0x00837530) appends the first message body, nothing left puts the text of
// 0x9A2E5F7B up as a dialog. Then the 0x100 words from +0x116C are numbered
// 0 to 255, one `mov WORD` per turn as the original writes them.
//
// The SEH frame -- `push 0xFFFFFFFF; push 0x00870619`, the trylevel written
// 0 at 0x0054D2BA and 1 at 0x0054D2EC -- is not reproduced: the module is
// built -fno-exceptions.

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

unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00586290: the base constructor. thiscall, `ret 0x4`. Ours.
using BaseFn = void* NFS_THISCALL(void* self, void* owner);

// 0x00592170: the slider row, ours as ConstructSliderRow_592170. thiscall,
// `ret 0x1C` -- seven stack words.
using RowFn = void* NFS_THISCALL(void* self, const char* screen,
                                 const char* label, const char* slider,
                                 unsigned char end, unsigned char has_handle,
                                 unsigned char first, unsigned char second);


// 0x00516AF0 and 0x005B8550: the package of a name and the object of a hash.
// Both ours (frontend/nodewalk.cpp).

// 0x00585B50: the record a key names. cdecl, one stack word, bare `ret`.
// Ours as FindKeyed_585b50.
using FindKeyedFn = void*(unsigned key);

// 0x00540D60 and 0x00540E30: the list is built and the first body appended.
// thiscall, nothing on the stack, bare `ret`. Both ours.
using SelfFn = void NFS_THISCALL(void* self);

// 0x0078C730: the static object at 0x009B4C08. cdecl, nothing on the stack.
// Ours as SingletonAt9b4c08.
using SingletonFn = void*();


// 0x00839770: cdecl, three stack words, bare `ret`. Ours as
// RequestCompletionSession::SendPayloadRequest.

// 0x00513BC0: the record summary, 0x27C bytes into the caller's buffer, and
// the buffer is what comes back. cdecl, two stack words. Ours.
using SummaryFn = void*(void* destination, void* record);

// 0x00837530: how much of the parsed document is left. cdecl, one stack
// word. Ours as Remaining_837530.

// 0x0056BC10: the text of a hash. cdecl, one stack word. Ours.

// 0x005865E0: the dialog. thiscall, five stack words, `ret 0x14`. Not ours.
using DialogFn = void NFS_THISCALL(void* self, unsigned key, int flag,
                                   const char* title, const void* body,
                                   int kind);

constexpr auto kJunk = NFS_DATA_LOCATION(rdata_0089E978);         // "junk"
constexpr auto kScrollArea = NFS_DATA_LOCATION(rdata_0089E96C);   // "scroll_area"
constexpr auto kScrollBar = NFS_DATA_LOCATION(rdata_0089E960);    // "scrollbar"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);        // ""

}  // namespace

LobbyChatDialog* NFS_THISCALL LobbyChatDialog::Construct(
    LobbyChatDialog* self, void* owner) {
    auto* const obj = static_cast<LobbyChatDialog*>(self);
    ::nfs::Named<BaseFn>(&::nfs::frontend::ConstructBaseScreen_586290)(self, owner);

    obj->field_0 = NFS_AT(rdata_0089E2AC, 0xc);
    obj->field_2c = 0u;
    obj->field_30 = 0;
    obj->field_31 = 0;
    obj->field_40 = 0;
    ::nfs::Named<RowFn>(&::nfs::frontend::ConstructSliderRow_592170)(Byte(self, 0x44),
                                      At<const char*>(self, 0x10),
                                      Text(NFS_LOCATION_ADDRESS(kScrollArea)), Text(NFS_LOCATION_ADDRESS(kJunk)), 1, 1, 0,
                                      1);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(Byte(self, 0xf8))->Initialize(
        const_cast<char*>(At<const char*>(self, 0x10)), Text(NFS_LOCATION_ADDRESS(kScrollBar)), 1, 0, 0);

    // 0x0054D2F9. Four guards, and the original leaves a nought behind every
    // one of them.
    void* found = nullptr;
    void* const name = At<void*>(self, 0x10);
    if (name != nullptr) {
        void* const package = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
        if (package != nullptr) {
            void* const object = static_cast<FEPackage*>(package)->FindObjectByHash(0x6d851451u);
            if (object != nullptr && At<unsigned>(object, 0x18) == 2u) {
                found = object;
            }
        }
    }

    // 0x0054D329. The nought is proved by the branch above, so it goes
    // through the barrier: without it GCC is free to fold the read below
    // into the arm that produced it.
    obj->field_1154 = found;
    void* const record = ::nfs::Opaque(found);
    obj->field_1158 =
        ::nfs::Named<FindKeyedFn>(&::nfs::frontend::FindKeyed_585b50)(At<unsigned>(record, 0x24));
    At<unsigned>(self, 0x115c) = At<unsigned>(record, 0x74);
    obj->field_1160 = At<unsigned>(record, 0x1c);
    At<unsigned>(self, 0x1164) = 0xcu;
    At<unsigned>(self, 0x1168) = 0u;
    obj->field_136c = 0;

    ::nfs::FillWords(Byte(self, 0x154), 0u, 0x400u);
    LobbyChatDialog::BuildMessageOptionList(obj);

    // 0x0054D386. The word 0x0091C39C is the one argument of 0x0078C790;
    // 0x0078C730 takes none, which is why one push serves both.
    void* const key = &reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0];
    void* allowed = ::nfs::net::SessionRecordLookup::FindByKey(
        ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), key);
    if (allowed == nullptr) {
        ::nfs::net::RequestCompletionSession::SendPayloadRequest(
            static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8)), key,
            reinterpret_cast<void*>(1u));
        allowed = ::nfs::net::SessionRecordLookup::FindByKey(
            ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), key);
    }

    unsigned char summary[kOnlinePlayerSummaryBytes];
    ::nfs::Named<SummaryFn>(&::nfs::frontend::BuildRecordSummary_513bc0)(summary, allowed);
    PublishOnlinePlayerSummary(summary);

    if (::nfs::net::DocumentPendingEntries::CountUnread(
            static_cast<::nfs::net::DocumentPendingEntries*>(NFS_OBJ(bss_0091C398))) != 0) {
        ::nfs::Named<SelfFn>(&::nfs::net::AppendFirstMessageBody_540e30)(self);
    } else {
        ::nfs::CodeAt<DialogFn>(0x005865e0u)(
            self, 0x6d851451u, 0, Text(NFS_LOCATION_ADDRESS(kEmpty)),
            reinterpret_cast<const void*>(::nfs::frontend::FindOrFallback(0x9a2e5f7bu)), 0x74);
    }

    // 0x0054D42A. The 0x100 slots are numbered, one word per turn.
    unsigned short* const slots =
        reinterpret_cast<unsigned short*>(Byte(self, 0x116c));
    for (unsigned index = 0u; index < 0x100u; ++index) {
        slots[index] = static_cast<unsigned short>(index);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054d270, nfs::frontend::LobbyChatDialog::Construct);
NFS_DIAGNOSTIC_CODE(0x0054d270, nfs::frontend::LobbyChatDialog::Construct);
