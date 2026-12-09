#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x0052F910 -- fill one row of an event list from a race record.
//
// thiscall with two stack arguments (`ret 0x8`): the row number and the record
// the row describes.  `this` is only ever read at +0x10, and the original
// reloads that word before every one of the four writes -- the calls in
// between are opaque and may have moved it, so the reloads are kept.
//
// What sits at +0x10 is a NAME, not a screen: 0x00516AF0 walks it byte by byte
// looking for the terminator (0x00516B01) before it hashes it.  Typing it
// `void*` would compile and work, but it would say the wrong thing about the
// field, so it is a `const char*` here.
//
// Four widget keys are built first, by four calls to 0x00573140 -- which is
// variadic and answers with a HASH of what it printed, not with the text
// (0x0057315D..0x00573162).  They are built up front and used far apart,
// which is why the original spills three of them into its frame
// (R-0x50 name, R-0x4C data, R-0x44 rival best) and keeps the icon in ebp.
//
// The icon write is 0x00525220 written out by hand rather than called: the
// original does the two lookups itself (0x00516AF0 for the screen, 0x005B8550
// for the widget) and then the store, and it tests the widget kind against 1
// where 0x00525220 tests it against 5 and 2.  Calling 0x00525220 here would be
// a call the original does not make, and a different test besides.
//
// 0x0056E090 and 0x0056E010 are switch tables over a small number, and they
// are stdcall, not thiscall: both open on `mov eax,DWORD PTR [esp+0x4]` and
// end on `ret 0x4`.  The `mov ecx,ds:0x91CF90` the original puts above each
// call is dead -- the callee overwrites ecx with its own first instruction --
// so it is not written here.
//
// The time at the end is `ratio * 4000.0 + 0.5` truncated.  0x005FBAD0 ends on
// `fdivr` (0x005FBAFB) and therefore hands back a value at the coprocessor's
// full width; both constants are read out of the image at 0x00893718 (4000.0)
// and 0x008933D4 (0.5) so that the arithmetic happens exactly where the
// original's happens.  The buffer 0x006547A0 spells the number into is 0x40
// bytes: the original's frame is 0x50 and the four words below the buffer are
// the three spilled keys and the number itself.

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

// 0x00573140 -- cdecl, variadic, bare `ret`: print into a buffer of its own
// and answer with bStringHash of the result.
using FormatHashFn = unsigned(const char* format, ...);

// 0x005FAA20 -- thiscall, nothing on the stack, bare `ret`: a small number
// describing the record (a sign-extended byte on its first path).

// 0x0056E090 and 0x0056E010 -- stdcall, one stack argument, `ret 0x4`: a
// switch that turns that number into a widget value.
using KindToValueFn = unsigned NFS_STDCALL(int kind);

// 0x00516AF0 -- thiscall, one stack argument, `ret 0x4`: the screen of the
// shell by name.

// 0x005B8550 -- thiscall, one stack argument, `ret 0x4`: the widget of a
// screen by key.

// 0x00525220 -- cdecl, three stack arguments, bare `ret`.
using SetValueFn = void(const char* screen, unsigned key, unsigned value);

// 0x005252D0 -- cdecl and variadic, bare `ret`.  Three of its call sites in
// the image push three words and one pushes four; the trailing text is a
// FORMAT, and everything after it is its arguments.
using SetTextFn = int (const char* screen, unsigned key, const char* format,
                       ...);

// 0x0056E560 -- cdecl, two stack arguments, bare `ret`: prefix and record in,
// a hash out.

// 0x005FBAD0 -- thiscall, nothing on the stack, bare `ret`.  It ends on
// `fdivr`, so the answer is on the register stack at full width.
using RatioFn = long double NFS_THISCALL(void* record);

// 0x006547A0 -- thiscall, two stack arguments, `ret 0x8`.  `this` is the
// address of the number, not the number.
using SpellFn = void NFS_THISCALL(int* value, char* out, int flags);

const char* const kIconFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089D7FC));
const char* const kNameFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089D7EC));
const char* const kDataFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089D7E4));
const char* const kRivalFormat = reinterpret_cast<const char*>(NFS_AT(rdata_0089D7D0));
const char* const kTrackPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_0089D7C4));
const char* const kTextFormat = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));

inline unsigned FormatHash(const char* format, unsigned row) {
    return ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(format, row);
}


}  // namespace

void NFS_THISCALL PublishEventRow_52f910(void* self, unsigned row,
                                         void* record) {
    const unsigned iconKey = FormatHash(kIconFormat, row);
    const unsigned nameKey = FormatHash(kNameFormat, row);
    const unsigned dataKey = FormatHash(kDataFormat, row);
    const unsigned rivalKey = FormatHash(kRivalFormat, row);

    const unsigned iconValue = ::nfs::CodeAt<KindToValueFn>(0x0056e090u)(
        static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->RaceType()));

    // 0x00525220 written out: the original does both lookups itself and tests
    // the widget kind against 1.
    const char* screen = At<const char*>(self, 0x10);
    if (screen != nullptr) {
        void* const node = ScreenPackageStack::FindCurrentPackage(screen);
        if (node != nullptr) {
            void* const widget =
                static_cast<FEPackage*>(node)->FindObjectByHash(iconKey);
            if (widget != nullptr && At<int>(widget, 0x18) == 1 &&
                At<unsigned>(widget, 0x24) != iconValue) {
                At<unsigned>(widget, 0x24) = iconValue;
                At<unsigned>(widget, 0x1c) |= 0x2400000u;
            }
        }
    }

    screen = At<const char*>(self, 0x10);
    ::nfs::CodeAt<SetValueFn>(0x00525220u)(
        screen, nameKey,
        ::nfs::CodeAt<KindToValueFn>(0x0056e010u)(
            static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->RaceType())));

    screen = At<const char*>(self, 0x10);
    ::nfs::CodeAt<SetValueFn>(0x00525220u)(
        screen, dataKey,
        ::nfs::frontend::language::EventTextKey(kTrackPrefix, record));

    int whole = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->NormalizedScalar()) *
            Global<float>(NFS_AT(sharedFloat4000)) +
        Global<float>(NFS_AT(sharedGeneralHalf)));

    char text[0x40];
    ::nfs::CodeAt<SpellFn>(0x006547a0u)(&whole, text, 0);

    ::nfs::frontend::FormatPackageText(At<const char*>(self, 0x10), rivalKey,
                                          kTextFormat, text);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052f910, nfs::frontend::PublishEventRow_52f910);
NFS_DIAGNOSTIC_CODE(0x0052f910, nfs::frontend::PublishEventRow_52f910);
