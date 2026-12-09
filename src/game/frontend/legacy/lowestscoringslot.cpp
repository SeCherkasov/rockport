#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// One member of the object that owns a table of two hundred twenty-byte slots
// at +0x00 and a table of twenty-six fifty-six-byte kind records at +0x8728.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The slot table: two hundred entries of twenty bytes, at the very start of
// the object. The original walks it twice -- five slots to a turn the first
// time, one to a turn the second -- and both walks cover the same range.
constexpr unsigned kSlotCount = 200u;
constexpr unsigned kSlotSize = 20u;

// The kind table, and the kind byte that indexes it.
constexpr unsigned kKindTableAt = 0x8728u;
constexpr unsigned kKindSize = 0x38u;
constexpr unsigned kKindLimit = 0x19u;

// A slot is out of play unless its first word is not -1, its flags at +0x0C
// carry something in the high nibble pair and have bit one set, and its kind
// byte at +0x11 names a record whose first byte is not 0xFF.
constexpr unsigned kSlotIdAt = 0x0u;
constexpr unsigned kSlotFlagsAt = 0xcu;
constexpr unsigned kSlotKindAt = 0x11u;
constexpr unsigned kFlagsMask = 0xf0000u;
constexpr unsigned kEmptyKind = 0xffu;

// 0x008F4310 is 0.25f, the factor the measurement is scaled by; 0x00891214 is
// 4294967296.0f, which appears only as the second half of MSVC's
// integer-to-float conversion for unsigned values.
constexpr auto kScale = NFS_DATA_LOCATION(data_008F4310);

// 0x00581730 -- what a slot measures. This in ecx, nothing on the stack, an
// integer in eax.
using MeasureFn = int NFS_THISCALL(const void* slot);


// The measurement of one slot, quartered and truncated. Both conversions are
// the unsigned ones -- the original tests the sign and adds 2^32 after `fild`
// on both of them -- so a measurement that comes back negative counts as an
// enormous positive number rather than as a small one.
//
// The product stays eighty bits wide on the way into the truncation, which is
// where the original leaves it, and comes back out as a whole number.
long double ScoreOf(const void* slot) {
    const int measured = ::nfs::CodeAt<MeasureFn>(0x00581730u)(slot);
    const long double spread =
        static_cast<long double>(static_cast<unsigned>(measured));
    const long double scaled =
        static_cast<long double>(Global<const float>(NFS_LOCATION_ADDRESS(kScale))) * spread;
    const int quartered = ::nfs::math::IntegerConversion::ToInt32(scaled);
    return static_cast<long double>(static_cast<unsigned>(quartered));
}

// The kind record a slot points at, or null when the slot is out of play.
//
// `demandOpen` is the one difference between the two walks: the first also
// requires the byte at +0x04 of the kind record to be set, and the second does
// not look at it at all.
//
// The original also tests the kind record's address against zero, between the
// 0xFF test and the read at +0x04. It is the object's own address plus a
// constant and cannot be zero; the test is left out here rather than written
// as a comparison GCC would drop anyway.
const unsigned char* KindOf(const void* self, const unsigned char* slot,
                            bool demandOpen) {
    if (*reinterpret_cast<const int*>(slot + kSlotIdAt) == -1) {
        return nullptr;
    }
    const unsigned flags =
        *reinterpret_cast<const unsigned*>(slot + kSlotFlagsAt);
    if ((flags & kFlagsMask) == 0u) {
        return nullptr;
    }
    if (((flags >> 1) & 1u) == 0u) {
        return nullptr;
    }
    const unsigned kind = slot[kSlotKindAt];
    if (kind > kKindLimit) {
        return nullptr;
    }
    const unsigned char* const entry =
        static_cast<const unsigned char*>(self) + kKindTableAt + kind * kKindSize;
    if (entry[0] == kEmptyKind) {
        return nullptr;
    }
    if (demandOpen && entry[4] == 0) {
        return nullptr;
    }
    return entry;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00590710 -- pick a slot out of the table, given one the caller already
// has.
//
// The original does it in two walks. The first is looking for the smallest
// rank -- the byte at +0x05 of a slot's kind record -- over every slot that is
// live, flagged and open. The second walks the same table again and, among the
// slots whose rank equals that smallest one, keeps the one with the smallest
// score. What comes back is that slot, unless the slot the caller passed in
// scores lower still, in which case the caller's own slot comes back.
//
// The first walk cannot find anything, and this is the original's own defect,
// carried over rather than corrected. The running smallest starts at -1 and
// the rank is a byte widened without sign, so every comparison is `0..255 <
// -1` and is false: the smallest rank stays -1 for the whole walk. The second
// walk then asks for slots whose rank *equals* -1 and finds none, so nothing
// is ever picked and the answer is always the caller's own slot.
//
// It is written out here the way it is written there, comparison for
// comparison, because the point of the replacement is to behave the same and
// not to decide what the code meant. What the compiler makes of a loop it can
// prove empty is the compiler's business; the answer is the same either way.
//
// The initial score, 0x4E6E6B28, is 1e9 -- the same "nothing yet" that the
// -1 is, spelled for a float.
//
// The score is measured twice for a slot that wins: once to compare and once
// to keep. 0x00581730 opens a handle, reads a field and releases the handle,
// so the two need not answer the same thing, and the original stores the
// second answer.
//
// thiscall, `ret 0x4`: one argument on the stack. The answer is a slot.
// ---------------------------------------------------------------------------

void* NFS_THISCALL PickLowestScoringSlot_590710(void* self, void* preferred) {
    unsigned char* const slots = static_cast<unsigned char*>(self);

    int lowestRank = -1;
    for (unsigned index = 0; index < kSlotCount; ++index) {
        const unsigned char* const slot = slots + index * kSlotSize;
        const unsigned char* const kind = KindOf(self, slot, true);
        if (kind == nullptr) {
            continue;
        }
        const int rank = kind[5];
        if (rank < lowestRank) {
            lowestRank = rank;
        }
    }

    float lowestScore = 1.0e9f;
    void* chosen = nullptr;
    for (unsigned index = 0; index < kSlotCount; ++index) {
        unsigned char* const slot = slots + index * kSlotSize;
        const unsigned char* const kind = KindOf(self, slot, false);
        if (kind == nullptr) {
            continue;
        }
        if (static_cast<int>(kind[5]) != lowestRank) {
            continue;
        }
        if (!(ScoreOf(slot) < static_cast<long double>(lowestScore))) {
            continue;
        }
        lowestScore = static_cast<float>(ScoreOf(slot));
        chosen = slot;
    }

    if (chosen == nullptr) {
        return preferred;
    }
    if (preferred != nullptr &&
        ScoreOf(preferred) < static_cast<long double>(lowestScore)) {
        return preferred;
    }
    return chosen;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00590710, nfs::frontend::PickLowestScoringSlot_590710);
NFS_DIAGNOSTIC_CODE(0x00590710, nfs::frontend::PickLowestScoringSlot_590710);
