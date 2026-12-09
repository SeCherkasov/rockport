#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/map/map_icon_categories.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00531760, 557 bytes, thiscall, bare `ret` -- `this` in ecx (`mov esi,ecx`
// at 0x0053176A) and no stack words; the `add esp,0x14` at 0x00531941 takes
// back the five locals. One caller: 0x005488B0. No exception frame.
//
// One distance published into one widget, and three widgets marked or cleared
// by what the record says.
//
// The position comes from two virtual calls, and the second is on the answer
// of the first: eax at 0x00531774 is what 0x00531771 returned, not the global
// it was loaded from. Read the other way round it would be a call through a
// vtable's first slot plus four, which is nothing. The chain is the one
// framesteps.cpp and tuninginputs.cpp walk -- the holder at [0x0092D87C], its
// slot 0x4, and then slot 0x60 of what that answers -- and the last answer is
// three words read at 0x0053177B..0x00531780.
//
// The middle word of those three is stored into the frame at 0x005317AC and
// never loaded again; the distance is flat, in the plane of the first and the
// third. So is the `add eax,0x20` at 0x0053179D: eax is overwritten at
// 0x005317BA before anything reads it.
//
// The distance itself, 0x00531791..0x005317D4, is
//
//     sqrt((record+0x20 - third)^2 + (record+0x24 + first)^2)
//
// with `record` the object at this+0x15C. The first word arrives negated
// (`fchs` at 0x00531798) and is then subtracted, which is the addition above;
// the negation of a float is exact, so the two readings are the same number.
// Everything up to the `fsqrt` stays on the register stack at full width and
// only the answer is narrowed, by the `fstp DWORD PTR [esp+0xC]` at
// 0x005317D4 -- hence the volatile slot, which is the only thing that makes
// GCC narrow it at -O3.
//
// Units are a byte: +0x3B of the object at [0x0091CF90]+0x10, compared against
// 1 at 0x005317C6. One value picks the suffix string 0x8569A26A and the
// divisor at 0x00894200, the other 0x867DCFD9 and 0x00891064. The suffix is
// fetched either way, at 0x005317E8, before the branch that may throw it away.
//
// What happens next turns on the record's own +0x2C. Anything but 1 formats
// "%$.1f %s" into widget 0xFEEEB39B -- 0x005252D0 is variadic, and this is the
// site that proves it: five words and a double go in and `add esp,0x18` takes
// twenty-four bytes back -- and then clears the same widget's subtree. Exactly
// 1 publishes nothing and marks it instead.
//
// The tail, 0x00531895..0x005318C5, looks the record's +0x2C up in the table
// of 0x14-byte entries at 0x008F3AB8: the key is each entry's +0x4, which is
// why the scan starts at 0x008F3ABC and stops before 0x008F3C10 -- seventeen
// entries -- and the value wanted is the entry's +0x10. A key that is not
// there leaves the index at zero, so the first entry's value is the answer;
// that is the `mov eax,0x8F3AB8` at 0x005318BB, not a failure path.
//
// A value of zero marks widget 0x9A5AB124 and stops. Anything else writes that
// value into the widget's +0x24 -- but only into a widget whose kind is 1 and
// only when +0x24 does not already hold it -- and then clears the subtree of
// the same widget, looked up a second time from scratch.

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

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A call through a table of function pointers that the object carries at its
// +0x0: `mov edx,[obj]; mov ecx,obj; call [edx+off]`, the object in ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(
        static_cast<unsigned char*>(At<void*>(object, 0x0)) + offset);
}

using QueryFn = void* NFS_THISCALL(void* self);

// 0x0056BC10: a string by hash, or the table's fallback. cdecl, one word.
// Replaced by nfs::frontend::FindOrFallback.

// 0x005252D0: format into the shared buffer and publish it into a named
// widget of a named screen. cdecl, variadic, bare `ret`. Replaced by
// nfs::frontend::Printf_5252d0.
using PublishFn = int(const char* screen, unsigned widget, const char* format,
                      ...);

// 0x00516AF0 and 0x005B8550: the screen by name and the widget by key.
// Replaced by nfs::frontend::LookupName and FindByMatcher.

const char* const kFormat = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D94C));

// The widget on the named screen, or null if any step of the lookup fails.
// The original writes this walk out four times; always_inline keeps the four.
inline __attribute__((always_inline)) void* WidgetOn(const char* screen,
                                                     unsigned key) {
    if (screen == nullptr) {
        return nullptr;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}

}  // namespace

void NFS_THISCALL PublishRangeToTarget_531760(void* self) {
    void* const holder = *static_cast<void**>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)));
    void* const owner = Slot<QueryFn>(holder, 0x4)(holder);
    const float* const place =
        static_cast<const float*>(Slot<QueryFn>(owner, 0x60)(owner));

    const float first = place[0];
    const float third = place[2];

    void* const record = At<void*>(self, 0x15c);
    const long double across = Wide(At<float>(record, 0x20)) - Wide(third);
    const long double along = Wide(At<float>(record, 0x24)) - (-Wide(first));

    volatile float narrowed = static_cast<float>(
        ::nfs::SquareRoot(across * across + along * along));
    const float distance = narrowed;

    const bool metric =
        At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0x3b) ==
        1u;
    const char* const suffix = reinterpret_cast<const char*>(
        ::nfs::frontend::FindOrFallback(metric ? 0x8569a26au
                                                            : 0x867dcfd9u));

    if (At<int>(record, 0x2c) != 1) {
        const float divisor =
            metric ? Constant(NFS_AT(sharedMillisecondsPerSecond)) : Constant(NFS_AT(sharedFloat1600));
        const long double scaled = Wide(distance) / Wide(divisor);
        ::nfs::frontend::FormatPackageText(
            At<const char*>(self, 0x10), 0xfeeeb39bu, kFormat,
            static_cast<double>(scaled), suffix);
        FEObject::ShowTree(reinterpret_cast<FEObject*>(WidgetOn(At<const char*>(self, 0x10), 0xfeeeb39bu)));
    } else {
        FEObject::HideTree(reinterpret_cast<FEObject*>(WidgetOn(At<const char*>(self, 0x10), 0xfeeeb39bu)));
    }

    const unsigned wanted = At<unsigned>(At<void*>(self, 0x15c), 0x2c);
    const unsigned value = MapIconCategories::FindByMask(wanted).rangeNameKey;

    if (value == 0u) {
        FEObject::HideTree(reinterpret_cast<FEObject*>(WidgetOn(At<const char*>(self, 0x10), 0x9a5ab124u)));
        return;
    }

    void* const widget = WidgetOn(At<const char*>(self, 0x10), 0x9a5ab124u);
    if (widget != nullptr && At<int>(widget, 0x18) == 1 &&
        At<unsigned>(widget, 0x24) != value) {
        // 0x005318FD..0x00531909: the flag word is read and raised first, the
        // key is stored next, and the flag word only then goes back.
        const unsigned flags = At<unsigned>(widget, 0x1c) | 0x02400000u;
        At<unsigned>(widget, 0x24) = value;
        At<unsigned>(widget, 0x1c) = flags;
    }

    FEObject::ShowTree(reinterpret_cast<FEObject*>(WidgetOn(At<const char*>(self, 0x10), 0x9a5ab124u)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00531760, nfs::frontend::PublishRangeToTarget_531760);
NFS_DIAGNOSTIC_CODE(0x00531760, nfs::frontend::PublishRangeToTarget_531760);
