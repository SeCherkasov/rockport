#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/festring.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/trax_chyron_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib
namespace nfs::frontend {
void* FindKeyed_585b50(unsigned key);
}  // namespace nfs::frontend
namespace nfs::str {
short* WidenCopy(short* dst, const char* src);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
float NFS_THISCALL WidestSuffix_586210(void* self, const unsigned short* text, unsigned flags);
}  // namespace nfs::sweep22



// 0x0058D670, 607 bytes, thiscall, bare `ret` -- `this` in ecx and nothing on
// the stack. The one caller is 0x00595E80.
//
// Three text widgets of the screen at `this`+0x10 are measured -- the keys are
// 0xF5387816, 0x11DB9E17 and 0x48097852 -- and the widest of the three decides
// which of three layout messages goes out. The measuring is 0x00586210, which
// answers the widest run of one wide string in one font; the string is the
// global at 0x008F3C48, 0x008F3C4C or 0x008F3C50 widened into 0x200 bytes of
// frame by 0x004611C0, and the font is the widget's +0x24 looked up through
// 0x00585B50 with the widget's +0x1C as flags.
//
// The running widest lives in a four-byte frame slot, so every candidate is
// rounded to float when it is kept and the comparison is float against the
// coprocessor's own answer. Both comparisons are `test ah,0x41` with `je`,
// which is the AND of C3 and C0 rather than its parity: zero means "greater",
// and everything else -- less, equal and unordered -- takes the new value. That
// is `if (!(best > candidate))`, and C++ says the same thing on a
// not-a-number, which is why it is written that way round.
//
// The two tests that follow are `test ah,0x41` with `jp` and `jnp`, and those
// do go by parity: "greater" and "unordered" share a branch. The first refuses
// with `jp`, so falling through is `best <= 185.0` (0x0089F3C0); the second
// takes `jnp`, so `best <= 250.0` (0x0089F3C4) keeps its value. Both are
// written as plain `<=`, which is false on a not-a-number in C++ exactly as the
// parity makes it false here.
//
// The three widgets have their text cleared afterwards (0x00515D70) with the
// same three globals, and three messages go out through 0x00516C90: the layout
// one just chosen, then one of the three TRAX positions, then one of the four
// mode names. The last carries no screen name at all -- the original pushes two
// zeros for it.
//
// The counter at `this`+0x2C is cleared unless it is already zero or
// 0x7FFFFFFF, and nothing else in the body reads it.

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

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x005251E0: the widget of a screen carrying one key. cdecl, two words, bare
// `ret`. Not ours.

// 0x00585B50: the font one key stands for. cdecl, one word, bare `ret`.
// Replaced by nfs::frontend::FindKeyed_585b50, hence CodeAt.
using FontFn = void*(unsigned key);

// 0x004611C0: bStrCpy widening bytes into words. cdecl, two words, bare `ret`.
// Replaced by nfs::str::WidenCopy, hence CodeAt.
using WidenFn = short*(short* destination, const char* source);

// 0x00586210: the widest run of that string in that font. thiscall, `ret 0x8`.
// It ends in `fld DWORD PTR [esp+0xc]`, so the answer is a float and not a
// wider value left on the stack. Replaced by
// nfs::sweep22::WidestSuffix_586210, hence CodeAt.
using MeasureFn = float NFS_THISCALL(void* font, const unsigned short* text,
                                     unsigned flags);

// 0x00515D70: clear a widget's text. cdecl, two words, bare `ret`. Ours now,
// frontend/movie.cpp.
using ClearTextFn = int (void* widget, const char* text);

// 0x005AF1C0: bStringHash of an upper-cased name. cdecl, one word. Replaced by
// nfs::str::HashUpperUnsigned, hence CodeAt.
using HashFn = unsigned(const char* text);

// 0x005FBD20: one bit of the record's flags. thiscall, nothing on the stack.
// Replaced by nfs::attrib::ReadFlag_5fbd20, hence CodeAt.

void Emit(void* first, const char* name) {
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), first, name, 0);
}

}  // namespace

void NFS_THISCALL SettleTraxHud_58d670(void* self) {
    auto* const obj = static_cast<::nfs::frontend::TraxChyronScreen*>(self);
    short text[0x100];

    const unsigned counter = obj->refreshStamp;
    if (counter != 0u && counter != 0x7fffffffu) {
        obj->refreshStamp = 0u;
    }

    void* const first = FEPackage::FindCurrentObjectByHash(
        obj->base.packageName, 0xf5387816u, FEObjectKind::Text);
    void* const second = FEPackage::FindCurrentObjectByHash(
        obj->base.packageName, 0x11db9e17u, FEObjectKind::Text);
    void* const third = FEPackage::FindCurrentObjectByHash(
        obj->base.packageName, 0x48097852u, FEObjectKind::Text);

    // The frame slot the running widest lives in: every value kept here is
    // rounded to float, and every comparison below reads it back rounded.
    volatile float best;

    {
        void* const font =
            ::nfs::Named<FontFn>(&::nfs::frontend::FindKeyed_585b50)(At<unsigned>(first, 0x24));
        ::nfs::Named<WidenFn>(&::nfs::str::WidenCopy)(text,
                                            Global<const char*>(NFS_AT(data_008F3C48)));
        best = ::nfs::Named<MeasureFn>(&::nfs::sweep22::WidestSuffix_586210)(
            font, reinterpret_cast<const unsigned short*>(text),
            At<unsigned>(first, 0x1c));
    }

    {
        void* const font =
            ::nfs::Named<FontFn>(&::nfs::frontend::FindKeyed_585b50)(At<unsigned>(second, 0x24));
        ::nfs::Named<WidenFn>(&::nfs::str::WidenCopy)(text,
                                            Global<const char*>(NFS_AT(data_008F3C4C)));
        const float candidate = ::nfs::Named<MeasureFn>(&::nfs::sweep22::WidestSuffix_586210)(
            font, reinterpret_cast<const unsigned short*>(text),
            At<unsigned>(second, 0x1c));
        if (!(best > candidate)) {
            best = candidate;
        }
    }

    {
        // This one widens before it looks the font up; the two above do it the
        // other way round, and the original does say so.
        ::nfs::Named<WidenFn>(&::nfs::str::WidenCopy)(text,
                                            Global<const char*>(NFS_AT(data_008F3C50)));
        void* const font =
            ::nfs::Named<FontFn>(&::nfs::frontend::FindKeyed_585b50)(At<unsigned>(third, 0x24));
        const float candidate = ::nfs::Named<MeasureFn>(&::nfs::sweep22::WidestSuffix_586210)(
            font, reinterpret_cast<const unsigned short*>(text),
            At<unsigned>(third, 0x1c));
        if (!(best > candidate)) {
            best = candidate;
        }
    }

    const float widest = best;
    unsigned layout;
    if (widest <= 185.0f) {  // 0x0089F3C0
        layout = 0x57521f29u;
    } else if (widest <= 250.0f) {  // 0x0089F3C4
        layout = 0x57520493u;
    } else {
        layout = 0x73d17048u;
    }

    ::nfs::frontend::FEString::Format(
        first, Global<const char*>(NFS_AT(data_008F3C48)));
    ::nfs::frontend::FEString::Format(
        second, Global<const char*>(NFS_AT(data_008F3C4C)));
    ::nfs::frontend::FEString::Format(
        third, Global<const char*>(NFS_AT(data_008F3C50)));

    Emit(reinterpret_cast<void*>(layout), obj->base.packageName);

    const char* position = Text(NFS_AT(rdata_008A164C));  // "TRAX_POS_1"
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
        position = Text(NFS_AT(rdata_008A1664));  // "TRAX_POS_2"
    } else {
        void* const manager = NFS_OBJ(bss_0091CB20, .field_00);
        void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if ((At<unsigned char>(manager, 0x1e) != 0 ||
             At<unsigned char>(manager, 0x1f) != 0) &&
            world != nullptr && At<void*>(world, 0x1968) != nullptr &&
            static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(world, 0x1968))->ReadFlag(0x8cb01abfu, 4u)) != 0) {
            position = Text(NFS_AT(rdata_008A1658));  // "TRAX_POS_3"
        }
    }
    Emit(reinterpret_cast<void*>(
             ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(position)),
         obj->base.packageName);

    const unsigned char wide = 1u;
    const char* mode;
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
        mode = wide != 0 ? Text(NFS_AT(rdata_008A163C))   // "WIDESCREEN_MODE"
                         : Text(NFS_AT(rdata_008A1630));  // "NORMAL_MODE"
    } else {
        mode = wide != 0 ? Text(NFS_AT(rdata_008A161C))   // "WIDESCREEN_MODEHUD"
                         : Text(NFS_AT(rdata_008A160C));  // "NORMAL_MODEHUD"
    }
    Emit(reinterpret_cast<void*>(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(mode)),
         nullptr);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058d670, nfs::frontend::SettleTraxHud_58d670);
NFS_DIAGNOSTIC_CODE(0x0058d670, nfs::frontend::SettleTraxHud_58d670);
