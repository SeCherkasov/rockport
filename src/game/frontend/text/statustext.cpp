#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/uionlineeam_options.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void* NFS_THISCALL ReadRecord_78cf80(void* /*self*/, void* record, void* owner);
}  // namespace nfs::net
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}  // namespace nfs::str



// 0x0053FCD0, 652 bytes, thiscall, `ret 0x4` -- `this` in ecx and one word on
// the stack: a 0x20-byte buffer the chosen text is written into. The one caller
// is 0x0054C0F0. The answer is a byte in al, and it is set explicitly on every
// path that reaches a `ret` (`mov al,0x1` three times, `xor al,al` twice), so
// the body answers a flag and not a number.
//
// Five global words are asked about before anything is done, and a refusal by
// any of them ends the body with a false and no text at all. The first pair is
// a conjunction and reads as one question -- 0x0091CF90's byte at +0x176 set
// while 0x0091C36C is clear -- and so does the second, which is 0x0091C370 set
// while bit 22 of 0x0091C390 is clear and 0x0091C344 is clear.
//
// Two flags are then collected into the frame, and the whole tail turns on
// their pair:
//
//   the first  -- whether 0x00591E90 finds a screen for the name at 0x008F32B0;
//   the second -- whether the record read below starts its string at +0x28 with
//                 a character.
//
// The record is 0x70 bytes of frame filled by 0x0078CF80, which is stdcall and
// takes the record and the owner on the stack. The two words are pushed before
// 0x0078C730 and survive it: that one is a singleton getter with no arguments
// and a bare `ret`, so it leaves the pair standing for the call after it. Its
// answer goes into ecx and nothing reads it -- 0x0078CF80 takes both of its
// words off the stack (`mov esi,DWORD PTR [esp+0x7c]` at 0x0078CF84 is the
// second of them). The getter is called for its side effect, which is that the
// object at 0x009B4C08 is constructed once.
//
// A third flag, in bl, says whether the two words at +0x20C and +0x16C of the
// slot behind 0x0079CA30 differ. The original asks 0x0079CA30 and 0x0078BBE0
// twice over rather than keeping the answer, and that is reproduced: the getter
// has a side effect the second call must see.
//
// Before the tail, the entry under 0x7AB5521A of the widget carrying
// 0x4B4E3889 is made current and its +0x10 cleared -- the three-step select
// this family repeats everywhere.
//
// The tail picks one of five texts. Four of them are announced to the widget
// first, through 0x00525220, and then formatted into the caller's buffer; the
// fifth (0x6729A51E) is only formatted, and it is the one path that formats a
// text and still answers false.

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

// 0x00591E90: the screen a name stands for, or a null. cdecl, one word.
using ScreenOfFn = void*(void* name);

// 0x0078C730: the object at 0x009B4C08, constructed once. cdecl, nothing on
// the stack. Replaced by nfs::frontend::SingletonAt9b4c08, hence CodeAt.
using SingletonFn = void*();

// 0x0078CF80: fill the 0x70-byte record from the owner's text. stdcall, two
// words. Replaced by nfs::net::ReadRecord_78cf80, hence CodeAt.
using ReadRecordFn = void* NFS_THISCALL (void* /*self*/, void* record, void* owner);

// 0x0079CA30: another singleton. cdecl, nothing on the stack. Replaced by
// nfs::net::RosterOwnerPrefix::Instance.

// 0x0078BBE0: its slot at +0x08, or a null. thiscall, nothing on the stack.
// Replaced by nfs::frontend::SlotAt8_78bbe0, hence CodeAt.
using SlotFn = void* NFS_THISCALL(void* self);

// 0x00516AF0: the owner of a screen name. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.

// 0x005B8550: the entry of that owner carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindByMatcher, hence CodeAt.

// 0x005B1360: the entry of a widget carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindEntryByKey, hence CodeAt.
using EntryFn = void* NFS_THISCALL(void* widget, unsigned key);

// 0x005B8400: make that entry the current one. thiscall, `ret 0x8`. Replaced
// by nfs::frontend::MakeEntryCurrent, hence CodeAt.
using CurrentFn = void NFS_THISCALL(void* widget, void* entry, char force);

// 0x00525220: announce one value on the widget. cdecl, three words.
using GiveFn = void(const char* screen, unsigned key, unsigned value);

// 0x0056BC10: the text behind a hash, or a fallback. cdecl, one word. Replaced
// by nfs::frontend::FindOrFallback, hence CodeAt.

// 0x00515E20: formats and ignores the size. Replaced by
// nfs::str::FormatIgnoringSize, hence CodeAt.
using FormatFn = int(char* destination, int size, const char* format, ...);

void WriteText(char* destination, unsigned hash) {
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
        destination, 0x20, ::nfs::frontend::language::LookupText(hash));
}

void GiveThenWrite(const char* screen, char* destination, unsigned hash) {
    ::nfs::CodeAt<GiveFn>(0x00525220u)(screen, 0x4b4e3889u, hash);
    WriteText(destination, hash);
}

}  // namespace

bool NFS_THISCALL PickStatusText_53fcd0(void* self, char* destination) {
    auto* const uiOnlineEAM_Options = static_cast<::nfs::frontend::UIOnlineEAM_Options*>(self);
    if (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x176) == 1u &&
        Global<int>(NFS_AT(bss_0091C36C)) == 0) {
        return false;
    }
    if (Global<int>(NFS_AT(bss_0091C370)) != 0 &&
        (NFS_OBJ(bss_0091C390, .field_00) & 0x400000u) == 0u &&
        Global<int>(NFS_AT(bss_0091C344)) == 0) {
        return false;
    }
    if (Global<int>(NFS_AT(bss_0091C358)) == 0) {
        return false;
    }
    if (Global<int>(NFS_AT(bss_0091C368)) != 0) {
        return false;
    }

    const bool hasScreen =
        ::nfs::CodeAt<ScreenOfFn>(0x00591e90u)(
            NFS_OBJ(data_008F32B0)) != nullptr;

    unsigned char record[0x70];
    ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
    ::nfs::Named<ReadRecordFn>(&::nfs::net::ReadRecord_78cf80)(nullptr, 
        record, reinterpret_cast<void*>(NFS_AT(bss_0091C340)));

    const bool hasName = record[0x28] != 0;

    bool counted = true;
    void* const slot =
        ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
            ::nfs::net::RosterOwnerPrefix::Instance());
    if (slot != nullptr) {
        void* const again = ::nfs::Named<SlotFn>(&::nfs::frontend::SlotAt8_78bbe0)(
            ::nfs::net::RosterOwnerPrefix::Instance());
        if (At<unsigned>(again, 0x20c) == At<unsigned>(again, 0x16c)) {
            counted = false;
        }
    }

    const char* const screen = uiOnlineEAM_Options->field_10;
    if (screen != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
        if (owner != nullptr) {
            void* const widget =
                static_cast<FEPackage*>(owner)->FindObjectByHash(0x4b4e3889u);
            if (widget != nullptr) {
                void* const entry =
                    static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(0x7ab5521au));
                if (entry != nullptr) {
                    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
                    At<unsigned>(entry, 0x10) = 0u;
                }
            }
        }
    }

    if (hasScreen && !hasName) {
        if ((NFS_OBJ(bss_0091C390, .field_00) & 0x20000u) != 0u ||
            Global<int>(NFS_AT(bss_0091C348)) != 0) {
            GiveThenWrite(uiOnlineEAM_Options->field_10, destination,
                          0x5632d96du);
            return true;
        }
        if (Global<int>(NFS_AT(bss_0091C37C)) == 0 || Global<int>(NFS_AT(bss_0091C344)) != 0 ||
            !counted) {
            return false;
        }
        GiveThenWrite(uiOnlineEAM_Options->field_10, destination, 0x3438b351u);
        return true;
    }

    if ((NFS_OBJ(bss_0091C390, .field_00) & 0x400000u) != 0u ||
        Global<int>(NFS_AT(bss_0091C344)) != 0) {
        GiveThenWrite(uiOnlineEAM_Options->field_10, destination, 0xc48a4103u);
        return true;
    }

    unsigned tail;
    __builtin_memcpy(&tail, record + 0x6c, sizeof(tail));

    if (Global<int>(NFS_AT(bss_0091C358)) != 0 && hasName && tail == 0u && !hasScreen) {
        GiveThenWrite(uiOnlineEAM_Options->field_10, destination, 0x23c37b11u);
        return true;
    }

    WriteText(destination, 0x6729a51eu);
    return false;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053fcd0, nfs::frontend::PickStatusText_53fcd0);
NFS_DIAGNOSTIC_CODE(0x0053fcd0, nfs::frontend::PickStatusText_53fcd0);
