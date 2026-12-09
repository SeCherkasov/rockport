#include "game/audio/banks/message_bank_generator_storage.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/csis_handle.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned Clock_834580();
void BuildVoiceChain_822c41(int slot, int kind, int variantSelector, int fourth, int fifth, int second, int seventh, int eighth, int ninth, int tenth, int , int , int thirteenth, int owner);
}  // namespace nfs::audio



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// The same, where the offset the original names is negative: several of the
// tables in this band are addressed from a pointer that stands in the middle
// of the record rather than at its head.
template <class T>
const T& Before(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------- counters

// 0x00830D40. One step of the five-word running total at
// 0x0090D234..0x0090D244, driven by the step count at 0x0090D248.
//
// It is not a plain wide counter. Each word is added to the one below it
// before it is stored, so the total the whole thing carries grows by the step
// count and then by itself: what comes out of the top word at 0x0090D234 is
// the answer, and it is what the three callers read.
//
// The carries are the `sbb r,r; neg r` MSVC writes for "did that unsigned
// addition wrap", and they are kept as the comparisons they stand for. The
// cascade at the end is separate from them: it fires only when the step count
// itself wraps to nought, and then walks upward one word at a time for as long
// as each one it touches wraps too.
unsigned AccumulateCounter_830d40() {
    auto& words = MessageBankGeneratorWords();
    const unsigned steps = words.stepCount;
    const unsigned first = words.lowWord;

    unsigned running = first + steps;
    unsigned carry = (running < steps || running < first) ? 1u : 0u;

    const unsigned second = words.lowerMiddleWord;
    words.lowWord = running;
    running += carry + second;

    const unsigned third = words.middleWord;
    carry = (running < second) ? 1u : 0u;
    words.lowerMiddleWord = running;
    running += carry + third;

    const unsigned fourth = words.upperMiddleWord;
    carry = (running < third) ? 1u : 0u;
    words.middleWord = running;
    running += carry + fourth;

    carry = (running < fourth) ? 1u : 0u;
    words.upperMiddleWord = running;

    unsigned total = words.highWord + running + carry;

    const unsigned stepped = steps + 1u;
    words.stepCount = stepped;
    words.highWord = total;

    if (stepped != 0u) {
        return total;
    }
    if (++words.lowWord != 0u) {
        return total;
    }
    if (++words.lowerMiddleWord != 0u) {
        return total;
    }
    if (++words.middleWord != 0u) {
        return total;
    }
    if (++words.upperMiddleWord != 0u) {
        return total;
    }
    ++total;
    words.highWord = total;
    return total;
}

// 0x0082fa40. Builds a 0x38-byte description of `request` through 0x00829230
// and lays seven of its words out into `out` in the order the caller's record
// wants them, answering with the word the description carries at +8.
//
// Before that it walks the index the pointer at 0x009c2964 heads: the word at
// +4 of the request is a signed tag, negative meaning "nothing", and it is a
// subscript into the table of 16-bit offsets at +0x1c of the head, bounded by
// the count at +0x12 of the block at +0x18. The entry it lands on is
// `block + offset*4`.
//
// Two nibbles of the caller's first word come from that entry -- bits 20..23
// of its words at +4 and +8, exchanged into bits 0..3 and 4..7 by the
// xor-and-xor the original writes out. The first of the two is written back
// before the second is computed, which is what makes the second read the
// already-patched word.
//
// The entry is reached through its address rather than a pointer: when the tag
// is out of range the original leaves it nought and reads from +4 of it
// anyway, and a null dereference written as such is something the compiler is
// entitled to reason away.
unsigned DescribeEntry_82fa40(const void* request, void* out) {
    const short tag = At<short>(request, 4);
    if (tag < 0) {
        return 0xFFFFFFFFu;
    }

    unsigned entry = 0;
    const unsigned char* const base = Global<const unsigned char*>(::nfs::audio::ActiveBankAddress());
    const unsigned char* const block = At<const unsigned char*>(base, 0x18);
    const int count = static_cast<int>(At<unsigned short>(block, 0x12));
    if (tag <= count) {
        const unsigned short* const offsets =
            At<const unsigned short*>(base, 0x1c);
        entry = reinterpret_cast<unsigned>(block) + offsets[tag] * 4u;
    }

    typedef int BuildFn(const void*, void*);
    unsigned description[14];
    ::nfs::CodeAt<BuildFn>(0x00829230u)(request, description);
    const unsigned answer = description[2];

    if (out != nullptr) {
        unsigned word = At<unsigned>(out, 0);
        const unsigned low = Global<unsigned>(entry + 4) >> 0x14;
        word ^= (low ^ word) & 0xFu;
        At<unsigned>(out, 0) = word;

        const unsigned high = Global<unsigned>(entry + 8) >> 0x14;
        const unsigned merged = ((high ^ word) & 0xF0u) ^ word;

        At<unsigned>(out, 0x04) = description[8];
        At<unsigned>(out, 0x08) = description[7];
        At<unsigned>(out, 0x0c) = description[6];
        At<unsigned>(out, 0x14) = description[10];
        At<unsigned>(out, 0x10) = description[11];
        At<unsigned>(out, 0x00) = merged;
        At<unsigned char>(out, 1) = static_cast<unsigned char>(answer);
        At<unsigned>(out, 0x18) = description[9];
    }

    return answer;
}

// 0x00823691. Walks the entries of `source`, writes two words about each into
// `out` and hands fourteen fields of it to 0x00822c41. The answer is always 1.
//
// The count is the byte at source+4 and it is copied into out[0] before
// anything else; nothing happens when it is nought. From there three cursors
// run together: the words at source+0x5c, one per entry; the words at out+4,
// two of them per entry, sixteen bytes apart from each other in the record
// they belong to; and the words at source+0x2c, four bytes per entry, read at
// -0x18, 0 and +0x18 from wherever they stand.
//
// The first word written is looked up in the table the pointer at 0x009c21f4
// heads: the row is the signed word at source+2, seventy-two entries wide, the
// column is the entry number, and the table's own four-byte head is skipped.
// It is that word, sign-extended, that goes to 0x00822c41 as the first of the
// fourteen.
//
// The count is read again out of out[0] on every turn (0x0082371e) rather than
// kept, and the loop is written that way here too. Nothing in the loop writes
// it, so it is the same number every time; it is the original's shape, not a
// claim that it changes.
//
// Two of the fourteen are nought, and one is not a field at all -- it is
// whether the word at source+0x10 is non-zero, made by `setne` at 0x0082370c
// off a test whose flags survive two instructions that do not touch them.
int EmitEntries_823691(unsigned char* out, const void* source) {
    typedef void EmitFn(int, int, int, int, int, int, int, int, int, int,
                        int, int, int, int);

    const unsigned char count = At<unsigned char>(source, 4);
    out[0] = count;
    if (count == 0) {
        return 1;
    }

    const unsigned char* const head = static_cast<const unsigned char*>(source);
    const unsigned short* names =
        reinterpret_cast<const unsigned short*>(head + 0x5c);
    const int* slots = reinterpret_cast<const int*>(head + 0x2c);
    unsigned short* cursor = reinterpret_cast<unsigned short*>(out + 4);

    const int row = At<short>(source, 2);

    int i = 0;
    do {
        cursor[6] = *names;

        const unsigned char* const table = Global<const unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
        const int index = i + row * 9 * 8;
        const short named = *reinterpret_cast<const short*>(
            table + static_cast<unsigned>(index) * 2u + 4u);
        cursor[0] = static_cast<unsigned short>(named);

        const int live = At<int>(source, 0x10);
        ::nfs::Named<EmitFn>(&::nfs::audio::BuildVoiceChain_822c41)(
            named,
            At<unsigned char>(source, 5),
            live != 0 ? 1 : 0,
            slots[-6],
            slots[0],
            slots[6],
            At<unsigned char>(source, 4),
            live,
            At<int>(source, 8),
            At<int>(source, 0xc),
            0,
            0,
            At<unsigned char>(source, 6),
            i);

        names += 1;
        ++i;
        cursor += 1;
        slots += 1;
    } while (i < static_cast<int>(out[0]));

    return 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830d40, nfs::audio::AccumulateCounter_830d40);
NFS_DIAGNOSTIC_CODE(0x00830d40, nfs::audio::AccumulateCounter_830d40);
NFS_BIND_CODE(0x0082fa40, nfs::audio::DescribeEntry_82fa40);
NFS_DIAGNOSTIC_CODE(0x0082fa40, nfs::audio::DescribeEntry_82fa40);
NFS_BIND_CODE(0x00823691, nfs::audio::EmitEntries_823691);
NFS_DIAGNOSTIC_CODE(0x00823691, nfs::audio::EmitEntries_823691);
