#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/fill.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/online_voice_invite_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char* name, const void* key);

}  // namespace nfs::frontend
namespace nfs::net {

}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13



// 0x005400B0, 1249 bytes, thiscall, bare `ret` at 0x00540582 and at 0x00540590
// -- `this` in ecx (`mov esi,ecx` at 0x005400CA) and no stack words. Two
// callers, 0x0054CCF0 and 0x0054CD80.
//
// The frame is aligned by hand (`push ebp; mov ebp,esp; and esp,0xFFFFFFF8;
// sub esp,0xC0` at 0x005400B0) and then four registers are pushed; ebx is
// zeroed at 0x005400C4 and stays nought to the end, which is why every `cmp
// r,ebx` below is a test against nought and every `push ebx` is a nought
// argument. The 0xC0 bytes the frame reserves are one buffer, and it is used
// only by the second half.
//
// The body is two independent halves chosen by the word at 0x0091CA8C, and
// they are written as two `if`s rather than an `if`/`else` because that is
// what the original does: the first is entered when the word is two
// (0x005400C6), falls through, and the second is entered when the word --
// re-read at 0x005402A0, after every call the first half made -- is one. Then
// comes a tail both halves share.
//
// Both halves are built out of four shapes, each of which appears several
// times with only its constants changed:
//
//   publish   0x005252D0 with the screen name at self+0x10, a key, and a
//             format string fetched by 0x0056BC10. It is cdecl variadic, and
//             the fourth word is a real vararg only where the caller cleans
//             0x0056BC10's own argument first: `add esp,0x4` at 0x005400E8 and
//             0x00540373 say four words, its absence at 0x005401DC, 0x005401F0
//             and 0x0054041B says three and leaves the key on the stack for
//             the `add esp,0x20`/`add esp,0x10` that follows.
//   select    the chain 0x00516AF0 -> 0x005B8550 -> 0x005B1360 -> 0x005B8400,
//             each step guarded against nought, and the found item's +0x10
//             cleared afterwards (0x0054013E and the four like it).
//   raise     an attach-scan: 0x00591D90 over the table 0x00572070 answers,
//             then self+0x94 entries of the array at self+0x90 are walked and
//             the LAST whose +0x10 carries the key wins (the loop at
//             0x00540271 does not break), and that one gets +0x1C |=
//             0x04000000. The count is unsigned (`jbe` at 0x00540269).
//   mark      0x00514C70 over the widget one key names, or over a nought when
//             the name or the owner or the widget is missing -- the `xor
//             eax,eax` at 0x005404A1 and 0x00540521 is on the failure path and
//             the nought is handed on all the same.
//
// First half, the word being two:
//
//   publish 0x63023AAE, format of 0x76BE33FF, vararg self+0x34 plus 0xC1
//   select  0xEA19FBDB / 0x1835D907
//   select  0x02DDF58C / 0x0016A259
//   select  0x949F4946 / 0x001744B3
//   publish 0xF9363F30, format of 0x4F876B6F
//   publish 0xFB8B67D1, format of 0x2C119933
//   select  0xFDE09072 / 0x0016A259
//   raise   0xB8A7C6CE
//   0x00515E90 with the name and 0xB8A7C6CD
//
// Second half, the word being one. It composes one parameter text in the 0xC0
// bytes of the frame and hands it to 0x0083D820:
//
//   the buffer cleared -- one byte at 0x005402AD, 0x2F dwords by `rep stos`,
//   then a word and a byte (0x005402C8 and 0x005402D4, both interleaved with
//   the pushes of the call that follows): 1 + 188 + 2 + 1 = 0xC0 exactly.
//   0x0083C880 'MYMSG' = 'I wanna talk to you!!!'
//   the host record: 0x00796D30 answers a singleton, 0x00797080 turns it into
//   the record. 0x00797080 reads nothing off its own frame and nothing out of
//   ecx -- its first instruction is a call -- but the original writes ecx
//   before calling it (0x005402E2), so the declaration keeps that write.
//   0x0083A980 'INTHOSTNAME' = record+0x220
//   0x0083A980 'EXTHOSTNAME' = record+0x20
//   0x0083C880 'DIRTYADDR'   = the text at record+0x1E0
//   0x0083D820(0x0078C8D0(0x0078C730()), 0x0091C39C, 0x766F6970, buffer, 0)
//   publish 0x63023AAE, format of 0x695D0495, vararg 0x0091C39C
//   select  0xEA19FBDB / 0x1835D907
//   select  0x02DDF58C / 0x0016A259
//   publish 0xFDE09072, format of 0x1A294DAD
//   raise   0xB8A7C6CC ; mark the widget of 0xF9363F30
//   raise   0xB8A7C6CD ; mark the widget of 0xFB8B67D1
//   0x00515E90 with the name and 0xB8A7C6CE
//   the byte at self+0x38 set to one
//
// The tail is 0x00516BE0 with 0x8CB81F09, the name, -4 and 0xFF -- the last
// two are `push 0xfffffffc` and `push 0xff` at 0x0054054C and 0x00540547, and
// the second really is one byte wide, not -1 -- and then self+0x40 is filled
// from the table again: the entry's +0x8C, and that holder's +0x10.
//
// The failure path of that last read is a deliberate null dereference. ecx is
// zeroed at 0x00540569 BEFORE the test, and the miss at 0x0054056D jumps to
// 0x00540583, which is `mov edx,DWORD PTR [ecx+0x10]` on that nought. The
// nought is proved by the branch, so GCC is free to fold the whole path away
// unless the pointer goes through ::nfs::Opaque.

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

// 0x0056BC10: a key turned into whatever the table holds for it, or the
// fallback. cdecl, one word, bare `ret`. Replaced by
// nfs::frontend::FindOrFallback, hence CodeAt.

// 0x005252D0: publish onto the screen one name identifies. cdecl variadic,
// bare `ret`. Still the game's own.
using PostFormatFn = int (const char* screen, unsigned key, const char* format,
                          ...);

// 0x00516AF0: the owner one name identifies. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.

// 0x005B8550: the entry of that owner carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindByMatcher, hence CodeAt.

// 0x005B1360: the child of that entry carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindEntryByKey, hence CodeAt.
using FindEntryByKeyFn = void* NFS_THISCALL(void* self, const void* key);

// 0x005B8400: that child made the current one. thiscall, `ret 0x8`. Replaced
// by nfs::frontend::MakeEntryCurrent, hence CodeAt.
using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

// 0x00515E90: the last attached child matching one key made current. cdecl,
// two words. Replaced by nfs::frontend::SelectAttachedByKey_515e90, hence
// CodeAt.
using SelectAttachedFn = void(const char* name, const void* key);


// 0x00591D90: that table searched, the answer taken one word further.
// thiscall, `ret 0x4`. Replaced by nfs::frontend::LookupField20, hence CodeAt.
using SearchFn = void* NFS_THISCALL(void* table, void* name);

// 0x0083C880 and 0x0083A980: one 'name=value' pair appended to a parameter
// text. cdecl, four words each. Replaced by nfs::net::PutEscapedParameter and
// nfs::net::ParameterTextEditor::PutInteger.

// 0x00796D30: a singleton. cdecl, nothing on the stack. Replaced by
// nfs::sweep13::GetSingleton_796d30, hence CodeAt.
using SingletonFn = void*();

// 0x00797080: that singleton's +0x38 turned into the host record, or nought.
// Nothing on the stack and a bare `ret`; the original hands it ecx all the
// same, so the declaration is thiscall with no stack words. Still the game's.
using HostRecordFn = void* NFS_THISCALL(void* self);

const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

void* OwnerOfName(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    return ScreenPackageStack::FindCurrentPackage(name);
}

// The chain written out once: the entry under `owner`, its child under
// `child`, that child made current and its +0x10 cleared. Every step gives up
// on a nought and none of them is a call the original would have made anyway.
void SelectAndClear(const char* name, unsigned owner, unsigned child) {
    void* const holder = OwnerOfName(name);
    if (holder == nullptr) {
        return;
    }
    void* const entry = static_cast<FEPackage*>(holder)->FindObjectByHash(owner);
    if (entry == nullptr) {
        return;
    }
    void* const item = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(reinterpret_cast<const void*>(child));
    if (item == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(item, 0);
    At<unsigned>(item, 0x10) = 0u;
}

// The widget the key names, or nought where any step of the way is missing.
void* WidgetOfKey(const char* name, unsigned key) {
    void* const holder = OwnerOfName(name);
    if (holder == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(holder)->FindObjectByHash(key);
}

// The attach-scan. The name is not guarded here -- the original walks straight
// into 0x00591D90 with whatever self+0x10 holds -- and the walk keeps the last
// match, not the first.
void RaiseAttachedByKey(const char* name, unsigned key) {
    void* const found = ::nfs::CodeAt<SearchFn>(0x00591d90u)(
        FEPackageManager::Current(), const_cast<char*>(name));
    if (found == nullptr) {
        return;
    }

    unsigned remaining = At<unsigned>(found, 0x94);
    if (remaining == 0u) {
        return;
    }

    void** cursor = At<void**>(found, 0x90);
    void* best = nullptr;
    do {
        void* const item = *cursor;
        if (At<unsigned>(item, 0x10) == key) {
            best = item;
        }
        ++cursor;
    } while (--remaining != 0u);

    if (best != nullptr) {
        At<unsigned>(best, 0x1c) |= 0x04000000u;
    }
}

}  // namespace

void NFS_THISCALL PublishTalkScreenFields_5400b0(void* self) {
    auto* const object = static_cast<::nfs::frontend::OnlineVoiceInviteScreen*>(self);

    if (::nfs::frontend::OnlineContactUiState::InvitationMode() == 2) {
        {
            const unsigned value = At<unsigned>(self, 0x34) + 0xc1u;
            const char* const screen = object->base.packageName;
            ::nfs::frontend::FormatPackageText(screen, 0x63023aaeu,
                 ::nfs::frontend::language::LookupText(0x76be33ffu), value);
        }

        SelectAndClear(object->base.packageName, 0xea19fbdbu, 0x1835d907u);
        SelectAndClear(object->base.packageName, 0x02ddf58cu, 0x0016a259u);
        SelectAndClear(object->base.packageName, 0x949f4946u, 0x001744b3u);

        ::nfs::frontend::FormatPackageText(object->base.packageName, 0xf9363f30u,
             ::nfs::frontend::language::LookupText(0x4f876b6fu));
        ::nfs::frontend::FormatPackageText(object->base.packageName, 0xfb8b67d1u,
             ::nfs::frontend::language::LookupText(0x2c119933u));

        SelectAndClear(object->base.packageName, 0xfde09072u, 0x0016a259u);
        RaiseAttachedByKey(object->base.packageName, 0xb8a7c6ceu);
        ::nfs::Named<SelectAttachedFn>(&::nfs::frontend::SelectAttachedByKey_515e90)(
            object->base.packageName,
            reinterpret_cast<const void*>(0xb8a7c6cdu));
    }

    if (::nfs::frontend::OnlineContactUiState::InvitationMode() == 1) {
        char text[0xc0];
        text[0] = '\0';
        ::nfs::ZeroWordsBlock(text + 1, 0x2fu);
        const unsigned short zeroWord = 0u;
        __builtin_memcpy(text + 0xbd, &zeroWord, 2);
        text[0xbf] = '\0';

        ::nfs::net::PutEscapedParameter(text, 0xc0, Text(NFS_AT(rdata_0089E27C)),
                                                Text(NFS_AT(rdata_0089E284)));

        void* const record = ::nfs::CodeAt<HostRecordFn>(0x00797080u)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)());
        ::nfs::net::ParameterTextEditor::PutInteger(text, 0xc0, Text(NFS_AT(rdata_0089E270)),
                                                 At<int>(record, 0x220));
        ::nfs::net::ParameterTextEditor::PutInteger(text, 0xc0, Text(NFS_AT(rdata_0089E264)),
                                                 At<int>(record, 0x20));
        ::nfs::net::PutEscapedParameter(
            text, 0xc0, Text(NFS_AT(rdata_0089E258)),
            reinterpret_cast<const char*>(
                static_cast<unsigned char*>(record) + 0x1e0));

        auto* const invitation = ::nfs::net::ChallengeReplies::ActiveLobbyInvitation();
        (void)::nfs::net::ChallengeReplies::OpenInvitation(
            invitation, Text(NFS_AT(bss_0091C39C)), 0x766f6970u, text, nullptr);

        ::nfs::frontend::FormatPackageText(object->base.packageName, 0x63023aaeu,
             ::nfs::frontend::language::LookupText(0x695d0495u),
             Text(NFS_AT(bss_0091C39C)));

        SelectAndClear(object->base.packageName, 0xea19fbdbu, 0x1835d907u);
        SelectAndClear(object->base.packageName, 0x02ddf58cu, 0x0016a259u);

        ::nfs::frontend::FormatPackageText(object->base.packageName, 0xfde09072u,
             ::nfs::frontend::language::LookupText(0x1a294dadu));

        RaiseAttachedByKey(object->base.packageName, 0xb8a7c6ccu);
        FEObject::HideTree(reinterpret_cast<FEObject*>(WidgetOfKey(object->base.packageName, 0xf9363f30u)));

        RaiseAttachedByKey(object->base.packageName, 0xb8a7c6cdu);
        FEObject::HideTree(reinterpret_cast<FEObject*>(WidgetOfKey(object->base.packageName, 0xfb8b67d1u)));

        ::nfs::Named<SelectAttachedFn>(&::nfs::frontend::SelectAttachedByKey_515e90)(
            object->base.packageName,
            reinterpret_cast<const void*>(0xb8a7c6ceu));
        object->unk_38 = 1u;
    }

    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8cb81f09u,
        object->base.packageName, -4, 0xff);

    void* const found = ::nfs::CodeAt<SearchFn>(0x00591d90u)(
        FEPackageManager::Current(),
        const_cast<char*>(object->base.packageName));

    void* holder = nullptr;
    if (found != nullptr) {
        holder = At<void*>(found, 0x8c);
    }
    object->unk_40 = At<unsigned>(::nfs::Opaque(holder), 0x10);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005400b0, nfs::frontend::PublishTalkScreenFields_5400b0);
NFS_DIAGNOSTIC_CODE(0x005400b0, nfs::frontend::PublishTalkScreenFields_5400b0);
