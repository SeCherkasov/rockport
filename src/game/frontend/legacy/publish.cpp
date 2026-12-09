#include "game/race/status/race_publication.h"
#include "game/frontend/screens/overall_rankings_screen.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/frontend/language/language_services.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/frontend/storage/multi_pool.h"
#include "game/frontend/scripts/fescript.h"
#include "game/frontend/widgets/fe_list.h"
#include "game/frontend/widgets/fe_image.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/fe_multi_image.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "game/frontend/widgets/fe_group.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/engine/fengine.h"
#include "core/fill.h"
#include "game/frontend/portoptions.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/packages/fepackagereader.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL PublishDifference_596bc0(void* self);
}  // namespace nfs::attrib
namespace nfs::frontend {
void MarkSubtree(void* node);
void NFS_THISCALL CountLine_596c50(void* self);
void NFS_THISCALL CountLine_596df0(void* self);
void NFS_THISCALL GapLine_597020(void* self);
void NFS_THISCALL RecordSpread_596b20(void* self);
void NFS_THISCALL SpeedLine_596e80(void* self);
void NFS_THISCALL SpreadLine_596f30(void* self);
void NFS_THISCALL StatLine_5968e0(void* self);
void NFS_THISCALL StatLine_5969a0(void* self);
void NFS_THISCALL StatLine_596a60(void* self);
void NFS_THISCALL TimeLine_596cd0(void* self);
void NFS_THISCALL TimeLine_596d60(void* self);
void NFS_THISCALL UpdateScrollArrows_589870(void* self, int position, int span, int steps, int index);
void ReportCode_513b50(void* screen, int code);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void* GetSingleton_799f50();
}  // namespace nfs::sweep13
namespace nfs::sweep22 {
void NFS_THISCALL ResetPage_588c90(void* self);
}  // namespace nfs::sweep22

namespace nfs::frontend {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x0079A9E0, 0x0078C730, 0x00572070 and 0x00799F50 -- cdecl, nothing on the
// stack; each
// answers a pointer. A word pushed ahead of one of these belongs to the call
// that follows it, because none of them takes or cleans a stack word.
using AskPointerFn = void*();

// 0x0045D3A0 -- thiscall, one stack word, `ret 0x4`; answers a count.
using CountFn = int NFS_THISCALL(void*, int);

// 0x00790370 and 0x00588250 -- thiscall, one stack word, `ret 0x4`; each
// answers a row.
using AskRowFn = void* NFS_THISCALL(void*, int);

// 0x00798270 -- thiscall, one stack word, `ret 0x4`.
using DropFn = void NFS_THISCALL(void*, const char*);

// 0x00798380 -- thiscall, three stack words, `ret 0xc`.
using DropRowFn = void NFS_THISCALL(void*, const char*, unsigned, int);

// 0x00460D20 -- bStrCmp, cdecl with two stack words.
using CompareTextFn = int(const char*, const char*);

// 0x00572E80 -- cdecl, two stack words; it reads the second as a byte.
using SetBitFn = void(unsigned, unsigned char);

// 0x0078C900 -- thiscall, one stack word, `ret 0x4`; answers a byte.
using AskFlagFn = unsigned char NFS_THISCALL(void*, const char*);

// 0x0078C8D0 -- thiscall, nothing on the stack, bare `ret`; answers the word
// at +0x108 of the object.
using AskSelfWordFn = void* NFS_THISCALL(void*);

// 0x0078C790 -- thiscall, one stack word, `ret 0x4`; answers a session.
using AskSessionFn = void* NFS_THISCALL(void*, const char*);

// 0x0078D070 -- thiscall, four stack words, `ret 0x10`; answers a number the
// body reads as signed.
using AskAnswerFn = int NFS_THISCALL(void*, const char*, int, void*, void*);

// 0x00513B50 -- cdecl, two stack words.
using ReportErrorFn = void(void*, int);

// 0x005141E0 -- thiscall, two stack words, `ret 0x8`.
using AskTextDialogFn = void NFS_THISCALL(void*, unsigned, const char*);

// 0x00516AF0 -- thiscall, one stack word, `ret 0x4`; the word is a screen at
// one of its call sites and a name at the other.
using FindWidgetFn = void* NFS_THISCALL(void*, const void*);

// 0x005B8550 and 0x005B1360 -- thiscall, one stack word, `ret 0x4`; each
// answers a child.
using FindChildFn = void* NFS_THISCALL(void*, unsigned);

// 0x005B8400 -- thiscall, two stack words, `ret 0x8`; it reads the second as
// a byte.
using RemoveChildFn = void NFS_THISCALL(void*, void*, unsigned char);

// 0x00515E20 and 0x004647E0 -- cdecl over a buffer, a size and a format;
// each takes the address of the word behind the format, so both are
// variadic.
using FormatLimitFn = int (char*, unsigned, const char*, ...);

// 0x005B5B70 and 0x00591D90 -- thiscall, one stack word, `ret 0x4`; each
// answers a screen or nothing.
using AskScreenFn = void* NFS_THISCALL(void*, const void*);

// 0x0053F560, 0x00593560 and 0x004DF6D0 -- thiscall, one stack word,
// `ret 0x4`.
using OnSelfWordFn = void NFS_THISCALL(void*, int);

// 0x0056BC10 -- cdecl, one stack word: the text for a hash.
using LocaliseFn = const char*(unsigned);

// 0x00598970 -- cdecl; it reads seven stack words and takes the address of
// the eighth.
using ReportFn = void(void*, unsigned, int, unsigned, unsigned, unsigned,
                      const char*, ...);

// 0x007935B0 -- thiscall, three stack words, `ret 0xc`; answers a row.
using AskEntryFn = void* NFS_THISCALL(void*, unsigned, int, int);

// 0x0083B8A0 -- cdecl, four stack words.
using DecodeFn = int (const void*, void*, unsigned, const char*);

// 0x005252D0 -- cdecl over a screen, a hash and a format; it takes the
// address of the word behind the format, so it is variadic.
using SetFieldFn = int(void*, unsigned, const char*, ...);

// 0x0053D810, 0x00588C90, 0x00593880, 0x00529310, 0x005295F0, 0x00529C10,
// 0x00529F10, 0x0052A290, 0x005968E0, 0x005969A0, 0x00596A60, 0x00596B20,
// 0x00596BC0, 0x00596C50, 0x00596CD0, 0x00596D60, 0x00596DF0, 0x00596E80,
// 0x00596F30, 0x00597020, 0x005B7C30, 0x005EED90, 0x005EBF90, 0x0077CE50,
// 0x005E5A00 and 0x005F5D40 -- thiscall, nothing on the stack, bare `ret`.
using OnSelfFn = void NFS_THISCALL(void*);

// 0x00589870 and 0x00546400 -- thiscall, four stack words, `ret 0x10`.
using PostRangeFn = void NFS_THISCALL(void*, int, int, int, int);

// 0x00514C70 -- cdecl, one stack word; it sorts a null argument out itself.
using OnPointerFn = void(void*);

// 0x00527DF0 -- cdecl, two stack words.
using OnPairFn = void(void*, unsigned);

// 0x005A5EA0 -- thiscall, one stack word, `ret 0x4`.
using SettleFn = void NFS_THISCALL(void*, int);

// 0x00525220 -- cdecl, three stack words.

// 0x005DBED0 -- thiscall, one stack word, `ret 0x4`.
using DropEntryFn = void NFS_THISCALL(void*, void*);

// 0x00597184, 0x005971DB and 0x00597225. Bits 0x40 and 0x8 of the word at
// +0x12C of the shared record each send the body to 0x005968E0 alone; with
// neither of them standing it takes the longer way.
inline bool Plain_597184() {
    const unsigned flags = At<unsigned>(Global<void*>(NFS_AT(bss_0091CF90)), 0x12c);
    return (flags & 0x40u) == 0 && (flags & 0x8u) == 0;
}

// 0x00652AC0 -- a jump to 0x007C66D0; cdecl, one stack word, and every call
// site cleans it.
using AllocFn = void*(unsigned);

// The bodies at 0x0050D780, 0x005BC050, 0x005BC1F0, 0x005BC6C0, 0x005BCC50,
// 0x005BDA40, 0x005BDD70, 0x005BE1C0, 0x005BE510, 0x005BE560, 0x005BEBC0 and
// 0x005BEE20 -- thiscall, nothing on the stack, bare `ret`; each answers the
// object it was given, which is how the two bodies below carry it on in eax.
using MakeFn = void* NFS_THISCALL(void*);

// 0x0050D700 -- thiscall, one stack word, `ret 0x4`.
using AddNodeFn = void NFS_THISCALL(void*, void*);

}  // namespace

// 0x005970E0. thiscall, two stack words, `ret 0x8`.
//
// Two tables over the same number at +0x1E0: the one at 0x005972A4 picks the
// hash the screen is told about, the one at 0x005972BC picks the run of
// calls that follows. Both leave anything past five alone.
void NFS_THISCALL Publish_5970e0(void* self, unsigned slot, void* source) {
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10), 0x2d691760u,
                                           0x4e706980u);

    switch (At<unsigned>(self, 0x1e0)) {
    case 0:
    case 2:
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                               At<unsigned>(self, 0x1f0),
                                               0x1135f776u);
        break;
    case 1:
    case 3:
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                               At<unsigned>(self, 0x1f0),
                                               0x7b8f45dfu);
        break;
    case 4:
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                               At<unsigned>(self, 0x1f0),
                                               0xac23368cu);
        break;
    case 5:
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                               At<unsigned>(self, 0x1f0),
                                               0xaef51e9du);
        break;
    default:
        break;
    }

    At<void*>(self, 0x3c + slot * 24) = At<void*>(source, 0x8);

    switch (At<unsigned>(self, 0x1e0)) {
    case 0:
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5969a0)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_596a60)(self);
        if (Plain_597184()) {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::RecordSpread_596b20)(self);
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::CountLine_596c50)(self);
        } else {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5968e0)(self);
        }
        ::nfs::CodeAt<DropEntryFn>(0x005dbed0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                                At<void*>(self, 0x1d4));
        break;
    case 1:
    case 3:
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5969a0)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_596a60)(self);
        if (Plain_597184()) {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::RecordSpread_596b20)(self);
            ::nfs::Named<OnSelfFn>(&::nfs::attrib::PublishDifference_596bc0)(self);
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::CountLine_596c50)(self);
        } else {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5968e0)(self);
        }
        break;
    case 2:
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::TimeLine_596cd0)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::TimeLine_596d60)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::CountLine_596df0)(self);
        if (Plain_597184()) {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::RecordSpread_596b20)(self);
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::CountLine_596c50)(self);
        } else {
            ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5968e0)(self);
        }
        break;
    case 4:
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_5969a0)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::StatLine_596a60)(self);
        ::nfs::CodeAt<DropEntryFn>(0x005dbed0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                                At<void*>(self, 0x1d4));
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::CountLine_596c50)(self);
        break;
    case 5:
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::SpeedLine_596e80)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::SpreadLine_596f30)(self);
        ::nfs::Named<OnSelfFn>(&::nfs::frontend::GapLine_597020)(self);
        break;
    default:
        break;
    }
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x005970e0, nfs::frontend::Publish_5970e0);
NFS_DIAGNOSTIC_CODE(0x005970e0, nfs::frontend::Publish_5970e0);
