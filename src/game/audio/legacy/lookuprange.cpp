#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// LookupRange, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

}  // namespace

// 0x0082FE00. Looks a value up in the row that belongs to one entry and answers
// what it finds, or hands the question on to 0x0082FD90 when the row has
// nothing for it.
//
// The row is reached in two steps off the table behind 0x009C2964: +0x18 is the
// base, +0x1C is a table of sixteen-bit offsets, and the row is
// `base + 4 * offsets[id]`. An id past the sixteen-bit count at base+0x12 is
// refused with -1, and so is a negative one; note the count is compared with
// `jg` and not `jge`, so an id *equal* to the count is allowed through.
//
// Which value is looked up depends on a match. The row's first word carries a
// five-bit slot number in bits 16..20; that slot of the table (at +0x40, the
// same twenty-four as everywhere in this band) holds a signed word at +0x06,
// and when it equals the id the value comes from that slot's own +0x08 -- bits
// 15..19, sign-extended and then held to seven bits. When it does not, the
// value is the caller's second argument, taken as it stands.
//
// On the matching path, and only when the row's top five bits are set without
// bit 31 and the caller's third argument is non-zero, the slot's +0x08 is
// rewritten: the sign-extended low fifteen bits are decremented and the five
// bits at 0xF8000 of that result are put back over the original, everything
// else left alone. A zero extracted value additionally puts -1 in the slot's
// word at +0x06.
//
// The lookup itself walks four-byte entries at row+0x10 -- a signed low bound,
// a signed high bound, and a signed word answer -- for as many as the five bits
// at 12..16 of the row's second word say. An entry that brackets the value and
// answers non-negative is the answer. Everything else -- no entry, an entry
// that answers negative, a count of zero -- ends in 0x0082FD90 with the count,
// the value and the row, and that call's answer is this function's.
int LookupRange_82fe00(int id, int fallback, int allowRewrite) {
    if (id < 0) {
        return -1;
    }

    unsigned char* const table = ReadAt<unsigned char*>(::nfs::audio::ActiveBankAddress());
    unsigned char* const base = Read<unsigned char*>(table, 0x18);
    if (id > int(Read<unsigned short>(base, 0x12))) {
        return -1;
    }

    const unsigned char* const offsets = Read<const unsigned char*>(table, 0x1c);
    unsigned char* const row =
        base + 4u * unsigned(Read<unsigned short>(offsets, 2 * id));
    if (row == nullptr) {
        return -1;
    }

    const unsigned first = Read<unsigned>(row, 0);
    const unsigned slot = (first >> 16) & 0x1fu;
    unsigned char* const owner = Read<unsigned char*>(table, int(0x40 + 4 * slot));

    int value;
    if (int(Read<short>(owner, 0x06)) == id) {
        const unsigned packed = Read<unsigned>(owner, 0x08);
        const int extracted = int(packed << 12) >> 27;
        value = int(unsigned(extracted) & 0x7fu);

        if (int(first & 0xf8000000u) > 0 && allowRewrite != 0) {
            unsigned lowered = packed & 0xffff8000u;
            lowered = unsigned(int(lowered << 12) >> 12);
            lowered -= 1u;
            lowered ^= packed;
            lowered &= 0xf8000u;
            lowered ^= packed;
            ::nfs::StoreWord(owner, 0x08, lowered);
            if (extracted == 0) {
                const short refused = -1;
                __builtin_memcpy(owner + 0x06, &refused, sizeof refused);
            }
        }
    } else {
        value = fallback;
    }

    const unsigned count = (Read<unsigned>(row, 4) >> 12) & 0x1fu;
    const unsigned char* const entries = row + 0x10;

    for (unsigned taken = 0; taken < count; ++taken) {
        if (value >= int(Read<signed char>(entries, int(4 * taken))) &&
            value <= int(Read<signed char>(entries, int(4 * taken + 1)))) {
            const int answer = int(Read<short>(entries, int(4 * taken + 2)));
            if (answer >= 0) {
                return answer;
            }
            break;
        }
    }

    return ::nfs::CodeAt<int(unsigned, int, const void*)>(0x0082fd90u)(
        count, value, entries);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082fe00, nfs::audio::LookupRange_82fe00);
NFS_DIAGNOSTIC_CODE(0x0082fe00, nfs::audio::LookupRange_82fe00);
