#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/registered_interface.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float Larger(float left, float right);
}  // namespace nfs::math
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



// 0x00599740 -- the sentence a named record shows: its own number, and the
// number it is measured against.
//
// This in ecx -- the caller loads the wording system into it at every call
// site -- five words on the stack and `ret 0x14`. The body never reads ecx.
//
//     out       the buffer the sentence is spelled into
//     name      which record this is; two of them are spelled differently
//     amount    where the record stands now
//     limit     what it is measured against
//     open      a byte: whether the record is still being worked on
//
// Three shapes come out of it. Two named records spell both numbers as whole
// thousandths through 0x006547A0 and join them with "%s/%s"; everything else
// hands the numbers straight to the formatter as "%$0.0f/%$0.0f". A record
// that is not open drops the first number on all three paths and shows only
// the limit.
//
// The original spends its argument slots as locals once it is done with them:
// the display value lands in the `open` slot, the two whole numbers in the
// `name` and `amount` slots. Nothing reads those arguments afterwards, so they
// are written here as locals of their own.
//
// The comparison that opens the body is `test ah,0x41` with `jne`, which keeps
// only "greater" on the falling edge -- the clamp happens on a strict, ordered
// `amount > limit` and a number that is not a number is left alone. The one
// inside the second named record is `test ah,0x44` with `jp`: of the four
// outcomes only "equal" has an odd number of the two masked bits set, so the
// falling edge is exactly `amount == 0`.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the game, addressed the way the original addresses it.
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The x87 stack holds more than a float, and the original leaves it that way
// until the store.
inline long double Wide(float value) { return value; }

// 0x004647C0 -- bSPrintf. cdecl, variadic.
using SPrintfFn = int(char* out, const char* format, ...);

// 0x006547A0 -- spell a whole number into a buffer. The number is in ecx by
// address, the buffer and a flag are on the stack; `ret 8`.
using SpellFn = void NFS_THISCALL(int* value, char* out, unsigned flags);

// 0x00401DC0 -- ours, nfs::math::Larger. cdecl, two stack words.
using LargerFn = float(float first, float second);


// The real vtable of an object: two dereferences, and the object rides in ecx.
inline void* VtableSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

inline void* AskPointer(void* object, unsigned offset) {
    return reinterpret_cast<void* NFS_THISCALL (*)(void*)>(
        VtableSlot(object, offset))(object);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // the float zero in .rdata
constexpr auto kScale = NFS_DATA_LOCATION(sharedFloat4000);     // 4000.0f
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);      // 0.5f
constexpr auto kArmed = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };     // the flag that opens the lookup
constexpr auto kHolder = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };    // a pointer to a pointer
constexpr auto kBothNumbers = NFS_DATA_LOCATION(rdata_008A1DC8);   // "%$0.0f/%$0.0f"
constexpr auto kOneNumber = NFS_DATA_LOCATION(rdata_0089D89C);     // "%$0.0f"
constexpr auto kBothWords = NFS_DATA_LOCATION(joinedPathFormat);     // "%s/%s"
constexpr auto kOneWord = NFS_DATA_LOCATION(singleStringFormat);       // "%s"

// Thousandths of the value, rounded by the half the original adds before the
// truncation.
inline int Whole(float value) {
    return ::nfs::math::IntegerConversion::ToInt32(Wide(value) * Global<float>(NFS_LOCATION_ADDRESS(kScale)) +
                              Global<float>(NFS_LOCATION_ADDRESS(kHalf)));
}

// The tail both named records share: each number spelled into a buffer of its
// own, and the two joined -- or only the second kept when the record is shut.
void SpellPair(char* out, float value, float limit, unsigned char open) {
    int first = Whole(value);
    char firstText[0x10];
    ::nfs::CodeAt<SpellFn>(0x006547a0u)(&first, firstText, 4u);

    int second = Whole(limit);
    char secondText[0x10];
    ::nfs::CodeAt<SpellFn>(0x006547a0u)(&second, secondText, 4u);

    if (open != 0) {
        ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(out, Text(NFS_LOCATION_ADDRESS(kBothWords)), firstText,
                                              secondText);
    } else {
        ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(out, Text(NFS_LOCATION_ADDRESS(kOneWord)), secondText);
    }
}

}  // namespace

void NFS_THISCALL cFrontendDatabase_SetMilestoneDescriptionString(void* system, char* out, unsigned name,
                             float amount, float limit, unsigned open) {
    static_cast<void>(system);

    const unsigned char armed = static_cast<unsigned char>(open);
    if (armed != 0 && amount > limit) {
        amount = limit;
    }

    if (name == 0x033fa23au) {
        SpellPair(out, amount, limit, armed);
        return;
    }

    if (name == 0x5392e4fdu) {
        // The display value starts as the record's own number. When that
        // number is nothing yet, the wording system asks the current entry how
        // far it has to go and shows the headroom instead -- never below zero.
        float display = amount;
        if (amount == Global<float>(NFS_LOCATION_ADDRESS(kZero)) && Global<unsigned>(NFS_LOCATION_ADDRESS(kArmed)) != 0u) {
            void* const owner = *reinterpret_cast<void**>(
                Global<void*>(NFS_LOCATION_ADDRESS(kHolder)));
            if (owner != nullptr) {
                void* const source = AskPointer(owner, 0x4);
                if (source != nullptr) {
                    void* fetched = nullptr;
                    if (static_cast<::nfs::sim::RegisteredInterface*>(source)->FindAndPublishKey(
                        ::nfs::CodeAddress(0x004040e0u), &fetched) !=
                        0) {
                        void* const record = AskPointer(fetched, 0xac);
                        if (record != nullptr) {
                            void* const entry = AskPointer(record, 0xa0);
                            if (entry != nullptr) {
                                const long double reading =
                                    reinterpret_cast<long double NFS_THISCALL (*)(
                                        void*)>(VtableSlot(entry, 0x18))(entry);
                                display = ::nfs::Named<LargerFn>(&::nfs::math::Larger)(
                                    0.0f,
                                    static_cast<float>(Wide(limit) - reading));
                            }
                        }
                    }
                }
            }
        }

        SpellPair(out, display, limit, armed);
        return;
    }

    if (armed != 0) {
        ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(out, Text(NFS_LOCATION_ADDRESS(kBothNumbers)), amount,
                                              limit);
    } else {
        ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(out, Text(NFS_LOCATION_ADDRESS(kOneNumber)), limit);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00599740, nfs::frontend::cFrontendDatabase_SetMilestoneDescriptionString);
NFS_DIAGNOSTIC_CODE(0x00599740, nfs::frontend::cFrontendDatabase_SetMilestoneDescriptionString);
