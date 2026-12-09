#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// 0x0049E7A0 -- mirror an array of 0x30-byte records, either in place or into a
// second array, following the permutation the owner keeps at +0x3C. thiscall,
// four stack arguments (`ret 0x10`), no calls out; the owner is read for two
// things only, the count at +0x8 and that permutation.
//
// MSVC unrolled every one of its loops four times and wrote each of the four
// combinations out in full, which is where the 3182 bytes go. There are only
// two bodies and two shapes:
//
//   in place  -- record i and record link[i] exchange, the sign flipped on
//                +0x10, +0x14 and +0x28 in both directions; done once per pair
//                (`cmp j,i; jle` keeps the half where j > i) and degenerating
//                into a plain negation where the permutation maps i to itself;
//   into two  -- record link[i] of the second array is written from record i of
//                the first, the same three fields negated on the way.
//
// and each shape appears twice, once behind the bitmask in the fourth argument
// and once without it when that argument is null. The tail runs on record 0
// alone: +0x18 and +0x1C take the negated +0x10 and +0x14, those two take the
// old +0x18 and +0x1C unchanged, and +0x20 and +0x28 flip sign. The third
// argument, read as a single byte at 0x0049EE2F and 0x0049F3B3, skips it.
//
// Fields +0x0C and +0x2C are never touched by any of the four bodies.
//
// The asymmetry inside the exchange is deliberate and not a tidy-up candidate.
// One side of each of +0x18..+0x24 is an integer move (`mov [ecx+0x18],ebx` at
// 0x0049EEF8) and the other goes through the register stack (`fld` at
// 0x0049EEF5 and `fstp` at 0x0049EEFE). The bits that land are the same for
// every value the game can hold there; a signalling NaN is the one that would
// tell them apart, and it would tell them apart in the original too.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kRecordSize = 0x30u;
constexpr unsigned kLinkStride = 0x70u;
constexpr unsigned kLinkBase = 0x3cu;

inline unsigned char* RecordAt(void* array, int index) {
    return static_cast<unsigned char*>(array) +
           static_cast<unsigned>(index) * kRecordSize;
}

inline int LinkAt(void* owner, int index) {
    return At<int>(owner, kLinkBase + static_cast<unsigned>(index) * kLinkStride);
}

inline bool Selected(const unsigned* mask, int index) {
    return (mask[index >> 5] & (1u << (index & 31))) != 0u;
}

// Record i against record j, j strictly above i. Read the first of each pair
// before writing either: the original loads the far side onto the register
// stack and only then stores over it.
void Exchange(void* high, void* low) {
    const float carriedFirst = At<float>(high, 0x10);
    At<float>(high, 0x10) = -At<float>(low, 0x10);
    At<float>(low, 0x10) = -carriedFirst;

    const float carriedSecond = At<float>(high, 0x14);
    At<float>(high, 0x14) = -At<float>(low, 0x14);
    At<float>(low, 0x14) = -carriedSecond;

    const float carriedThird = At<float>(high, 0x18);
    ::nfs::StoreWord(high, 0x18, At<unsigned>(low, 0x18));
    At<float>(low, 0x18) = carriedThird;

    const float carriedFourth = At<float>(high, 0x1c);
    ::nfs::StoreWord(high, 0x1c, At<unsigned>(low, 0x1c));
    At<float>(low, 0x1c) = carriedFourth;

    const float carriedFifth = At<float>(high, 0x20);
    ::nfs::StoreWord(high, 0x20, At<unsigned>(low, 0x20));
    At<float>(low, 0x20) = carriedFifth;

    const float carriedSixth = At<float>(high, 0x24);
    ::nfs::StoreWord(high, 0x24, At<unsigned>(low, 0x24));
    At<float>(low, 0x24) = carriedSixth;

    const float carriedLast = At<float>(high, 0x28);
    At<float>(high, 0x28) = -At<float>(low, 0x28);
    At<float>(low, 0x28) = -carriedLast;
}

// Where the permutation maps a record to itself the exchange collapses to this:
// only the three signed fields move, and each of them lands on itself negated.
void NegateInPlace(void* record) {
    At<float>(record, 0x10) = -At<float>(record, 0x10);
    At<float>(record, 0x14) = -At<float>(record, 0x14);
    At<float>(record, 0x28) = -At<float>(record, 0x28);
}

void CopyMirrored(void* target, void* source) {
    ::nfs::StoreWord(target, 0x00, At<unsigned>(source, 0x00));
    ::nfs::StoreWord(target, 0x04, At<unsigned>(source, 0x04));
    ::nfs::StoreWord(target, 0x08, At<unsigned>(source, 0x08));
    At<float>(target, 0x10) = -At<float>(source, 0x10);
    At<float>(target, 0x14) = -At<float>(source, 0x14);
    ::nfs::StoreWord(target, 0x18, At<unsigned>(source, 0x18));
    ::nfs::StoreWord(target, 0x1c, At<unsigned>(source, 0x1c));
    ::nfs::StoreWord(target, 0x20, At<unsigned>(source, 0x20));
    ::nfs::StoreWord(target, 0x24, At<unsigned>(source, 0x24));
    At<float>(target, 0x28) = -At<float>(source, 0x28);
}

// Record 0 alone, at 0x0049EE3B and again at 0x0049F3BB. All four sources are
// read before the first store, so the order among the stores does not matter --
// and it differs between the two copies.
void RotateFirst(void* record) {
    const float first = At<float>(record, 0x10);
    const float second = At<float>(record, 0x14);
    const unsigned third = At<unsigned>(record, 0x18);
    const unsigned fourth = At<unsigned>(record, 0x1c);

    At<float>(record, 0x18) = -first;
    At<float>(record, 0x1c) = -second;
    At<float>(record, 0x20) = -At<float>(record, 0x20);
    ::nfs::StoreWord(record, 0x10, third);
    At<float>(record, 0x28) = -At<float>(record, 0x28);
    ::nfs::StoreWord(record, 0x14, fourth);
}

}  // namespace

void NFS_THISCALL MirrorRecordsThroughLinks_49e7a0(void* self, void* source,
                                                   void* target,
                                                   unsigned char keepFirst,
                                                   const unsigned* mask) {
    const int count = At<int>(self, 0x08);

    if (source == target) {
        for (int index = 0; index < count; ++index) {
            if (mask != nullptr && !Selected(mask, index)) {
                continue;
            }
            const int linked = LinkAt(self, index);
            if (linked > index) {
                Exchange(RecordAt(target, linked), RecordAt(target, index));
            } else if (linked == index) {
                NegateInPlace(RecordAt(target, index));
            }
        }
    } else {
        for (int index = 0; index < count; ++index) {
            if (mask != nullptr && !Selected(mask, index)) {
                continue;
            }
            CopyMirrored(RecordAt(target, LinkAt(self, index)),
                         RecordAt(source, index));
        }
    }

    if (keepFirst == 0) {
        RotateFirst(target);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e7a0, nfs::audio::MirrorRecordsThroughLinks_49e7a0);
NFS_DIAGNOSTIC_CODE(0x0049e7a0, nfs::audio::MirrorRecordsThroughLinks_49e7a0);
