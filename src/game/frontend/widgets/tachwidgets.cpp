#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL IsInductionOne_7afae0(void* self);;
using IsInductionOne_7afae0Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
float EngineRedLine_66c560(void* owner);
}  // namespace nfs::attrib
namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x007B2460 and 0x007B1970 -- point the five tachometer/turbo widgets of a
// HUD screen at the art set that belongs to the car's redline, and show or
// hide the turbo group.
//
// The two bodies are the same screen refresh written twice, and the only
// difference between them is where the two numbers come from.  Both end on a
// bare `ret` with nothing on the stack, both take their screen out of +0x10 of
// `this`, and both walk the same five widget keys in the same order.
//
//   0x007B2460 asks the attribute system for the engine of the collection at
//   0x009B9EC8 and rounds the answer into one of four ceilings; the HUD index
//   comes off the object at +0xC of what 0x009BA080 points at.
//
//   0x007B1970 has both numbers handed to it: the ceiling is the word at
//   +0x1C4 of `this`, already formatted with `%0.4d`, and the owner of the HUD
//   index is +0xC of whatever the virtual slot at +0x14 answers with.
//
// The ceiling in 0x007B2460 is a four-way ladder that MSVC wrote with only two
// branches (0x007B2478..0x007B24AB).  Above 9500 it is 10000, above 8500 it is
// 9000, and the last pair is `setle` against 7500 turned into a mask:
// `cl = (rpm <= 0x1D4C); ecx = (cl - 1) & 0x3E8; ecx += 0x1B58`, which is 7000
// when the test holds and 8000 when it does not.
//
// 0x00747AC0 is thiscall and the `this` it needs is NOT its own: its thirteen
// bytes never write ecx, and 0x00739730 -- the function it calls -- opens on
// `mov ax,WORD PTR [ecx+0xa]`.  The register carries the owner straight
// through.  Declared stdcall, as the two dead `mov ecx,...` above the call
// invite, the lookup would read its table out of whatever GCC left in ecx.
// This is the `make livein` class, and nothing else would have seen it: the
// operand of `ret` agrees (0x8, two stack words), the addresses agree, and the
// argument count agrees.
//
// Both bodies keep all six format strings at the image's own addresses rather
// than spelling them again, so `make consts` sees the same words the original
// mentions.  0x008A0EA0 is the tail of 'E%d_LINES_%2.2d' at 0x008A0E9F -- MSVC
// shared the suffix, and the `push` in the code names the shorter one.
//
// The turbo pair is the only conditional part: 0x007AFAE0 answers a bool about
// the object at 0x009B9EC0, and on false the two turbo widgets are left alone
// and the group at 0xC5D551B7 is marked instead of cleared.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00573140 -- cdecl and variadic.  It does not answer with a string: it
// prints into a 0x100-byte buffer of its own and returns bStringHash of the
// result (0x0057315D..0x00573162).
using FormatHashFn = unsigned(const char* format, ...);

// 0x00747AC0 -- thiscall, two stack arguments, `ret 0x8`.  See the note above:
// the owner travels in ecx and the body itself never writes the register.
using LookupIndexFn = int NFS_THISCALL(void* owner, unsigned key,
                                       int fallback);

// 0x0066C560 -- cdecl, one stack argument, bare `ret`.  It reads attribute
// 0xF1F5FBC7 ('engine') of the collection it is given and answers the word at
// +0x58 of it as a float: the body ends `fld DWORD PTR [esp]; add esp,0x18;
// ret`, so the answer is narrow and `float` says exactly what it is.
using EngineValueFn = float(void* collection);

// 0x005251A0 -- cdecl, two stack arguments, bare `ret`: the widget of a screen
// by key, or null.

// 0x00515B90 -- cdecl, two stack arguments, bare `ret`: write a word into a
// widget and mark it dirty.  It guards its own null.
using SetFieldFn = void(void* widget, unsigned value);

// 0x00524850 -- ours (frontend/nodewalk.cpp), cdecl, two stack arguments.

// 0x007AFAE0 -- thiscall, nothing on the stack, answer in al.
using TurboShownFn = bool NFS_THISCALL (void* self);

// The slot at +0x14 of the vtable, i.e. index 5.  It is a real vtable -- the
// original reads `mov eax,[esi]` and then `call DWORD PTR [eax+0x14]` with esi
// still in ecx -- so the object travels in ecx and the call is thiscall.
using HolderSlotFn = void* NFS_THISCALL(void* self);

// The five widget keys, in the order the original writes them.
constexpr unsigned kLinesWidget = 0xc0721eb9u;
constexpr unsigned kTachFillWidget = 0x05d19f25u;
constexpr unsigned kTachNeedleWidget = 0xd312f0cbu;
constexpr unsigned kTurboLinesWidget = 0xc62ad685u;
constexpr unsigned kTurboNeedleWidget = 0x8fe2a217u;
constexpr unsigned kTurboGroup = 0xc5d551b7u;

const char* const kHudIndexName = reinterpret_cast<const char*>(NFS_AT(rdata_008A15F4));
const char* const kLinesFormat = reinterpret_cast<const char*>(NFS_AT(rdata_008A0E9C, 0x4));
const char* const kPaddedLinesFormat =
    reinterpret_cast<const char*>(NFS_AT(rdata_008B7368));
const char* const kTachFillFormat = reinterpret_cast<const char*>(NFS_AT(rdata_008A1C48));
const char* const kTachNeedleFormat =
    reinterpret_cast<const char*>(NFS_AT(rdata_008A1C20));
const char* const kTurboLinesFormat =
    reinterpret_cast<const char*>(NFS_AT(rdata_008A1C34));
const char* const kTurboNeedleFormat =
    reinterpret_cast<const char*>(NFS_AT(rdata_008A1C0C));


inline void SetField(void* screen, unsigned widget, unsigned value) {
    ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetField24_515b90)(
        FEPackage::FindCurrentObjectByHash(static_cast<const char*>(screen), widget, FEObjectKind::Image), value);
}

// The body the two entry points share.  `self` is reloaded for every widget,
// exactly as the original reloads `[esi+0x10]` before each of the five, and
// the group at the end is taken from the same place.
inline void PointAtSet(void* self, unsigned linesKey, int hud) {
    SetField(At<void*>(self, 0x10), kLinesWidget, linesKey);
    SetField(At<void*>(self, 0x10), kTachFillWidget,
             ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kTachFillFormat, hud));
    SetField(At<void*>(self, 0x10), kTachNeedleWidget,
             ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kTachNeedleFormat, hud));

    if (::nfs::Named<::nfs::frontend::IsInductionOne_7afae0Fn>(&::nfs::frontend::IsInductionOne_7afae0)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage))) != 0) {
        SetField(
            At<void*>(self, 0x10), kTurboLinesWidget,
            ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kTurboLinesFormat, hud));
        SetField(
            At<void*>(self, 0x10), kTurboNeedleWidget,
            ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kTurboNeedleFormat, hud));
        FEObject::ShowTree(
            FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), kTurboGroup));
    } else {
        FEObject::HideTree(
            FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), kTurboGroup));
    }
}

}  // namespace

void NFS_THISCALL RefreshTachByRedline_7b2460(void* self) {
    const int redline = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(
        ::nfs::Named<EngineValueFn>(&::nfs::attrib::EngineRedLine_66c560)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage, __builtin_offsetof(::nfs::frontend::CarCustomizeManager, unk_8))))));

    unsigned ceiling;
    if (redline > 0x251c) {
        ceiling = 0x2710u;
    } else if (redline > 0x2134) {
        ceiling = 0x2328u;
    } else if (redline <= 0x1d4c) {
        ceiling = 0x1b58u;
    } else {
        ceiling = 0x1f40u;
    }

    void* const owner = At<void*>(NFS_OBJ(carCustomizationStorage, .manager.field_1c0), 0xc);
    const int hud = ::nfs::CodeAt<LookupIndexFn>(0x00747ac0u)(
        owner, ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kHudIndexName), 0);

    PointAtSet(self, ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(kLinesFormat,
                                                              ceiling, hud),
               hud);
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b2460, nfs::frontend::RefreshTachByRedline_7b2460);
NFS_DIAGNOSTIC_CODE(0x007b2460, nfs::frontend::RefreshTachByRedline_7b2460);
