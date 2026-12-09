#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/string/formatting/formatter.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int QueuedBytes_82fd50(void* record);
}  // namespace nfs::audio


// Bodies of EA library unit 22 that have no file of their own yet.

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

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The sixteen-bit mirror of ::nfs::StoreWord: a copy of the bytes rather than
// an access through a type, for the halves that share a word with a dword
// field.
inline void StoreHalf(void* base, unsigned offset, unsigned short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// The zero fill the original writes as `rep stos DWORD`, kept as that one
// instruction. Spelled as a loop in C++ it becomes a call to memset at -O3,
// and the original makes no call there.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// The scan to the terminator the original writes out inline. A loop over
// bytes here is a shape -O3 answers with a call to strlen.
inline const char* FindTerminator(const char* text) {
    const char* at = text;
    __asm__ volatile(
        "1: cmpb $0,(%0)\n\t"
        "je 2f\n\t"
        "incl %0\n\t"
        "jmp 1b\n"
        "2:"
        : "+r"(at)
        :
        : "cc", "memory");
    return at;
}

// The byte copy the original writes as a three-instruction loop, terminator
// included. Same reason as the fill above: written as a loop in C++ this is
// strcpy, where the original makes no call.
inline void CopyTextInclusive(char* to, const char* from) {
    __asm__ volatile(
        "1: movb (%1),%%al\n\t"
        "movb %%al,(%0)\n\t"
        "incl %1\n\t"
        "incl %0\n\t"
        "testb %%al,%%al\n\t"
        "jne 1b"
        : "+r"(to), "+r"(from)
        :
        : "al", "cc", "memory");
}

// The base of the table of slots. It is a pointer in `.data`, and the
// original re-reads it at every use rather than holding it; so does the code
// below.
inline unsigned char* SlotTable() {
    return Global<unsigned char*>(::nfs::audio::ActiveBankAddress());
}

}  // namespace

// 0x0082C880. Takes a slot claim -- a bit mask -- and a path, builds the
// 0x140-byte record for that slot and hangs it on the table at +0x40.
// Answers the slot's number, or one of three negative codes.
//
// The mask carries three fields at once, and all three have to be there:
//
//   bits 0..23   which of the twenty-four slots is being claimed. The lowest
//                set bit wins, and its position is the slot number;
//   bits 24..27  present but never read here; only tested for nought;
//   bits 28..31  a second number, 0..3, again the lowest set bit. It goes
//                into the record's name, and when it is exactly bit 28 it
//                also sets the top bit of the flag word at +0x08.
//
// The three refusals, in the order the original tests them: -8 when any of
// the three fields is empty, -13 when the slot already holds a record, and
// -108 when the allocation at 0x00829480 answers null.
//
// The record is zeroed whole and then written field by field, and the order
// below is the original's exactly. Two of those writes depend on it: the
// dword at +0x11C is set to -1 *before* the name is formatted into +0xFC,
// and +0x11C is the bound of the run the name is then cleaned over; and
// +0x120 takes its marker before the path is copied to +0x7C, which is an
// unbounded copy that could reach it.
//
// The name is `%x%s` of the second number plus one and of the last component
// of the path. It is then cleaned in place: from the second character on,
// anything that is not a letter or a digit -- and everything after the first
// such character -- becomes a space, up to +0x108, where a terminator goes
// instead. The comparisons the original makes are signed, so a byte at or
// above 0x80 is not a letter. Whatever survives, +0x107 is cleared at the
// end, so the name is eleven characters at most.
int CreateSlotRecord_82c880(int claim, const char* path) {
    if ((claim & 0x00ffffff) == 0 || (claim & 0x0f000000) == 0 ||
        (claim & 0xf0000000) == 0) {
        return -8;
    }

    int slot = 0;
    while ((claim & (1 << slot)) == 0 && slot < 0x18) {
        ++slot;
    }

    const unsigned high = static_cast<unsigned>(claim) & 0xff000000u;

    if (At<void*>(SlotTable(), 0x40u + static_cast<unsigned>(slot) * 4u) !=
        nullptr) {
        return -13;
    }

    unsigned char* const record = reinterpret_cast<unsigned char*>(
        AudioGroupRegistry::Allocate(0x140u));
    if (record == nullptr) {
        return -108;
    }
    ZeroWords(record, 0x50u);

    At<unsigned char>(record, 0x00) = static_cast<unsigned char>(slot);

    unsigned flags = At<unsigned>(record, 0x08);
    flags &= 0xfbffffffu;
    ::nfs::StoreWord(record, 0x08, flags);

    At<unsigned char>(record, 0x02) = NFS_OBJ(data_0090D1E0);

    unsigned word4;
    __builtin_memcpy(&word4, record + 0x04, sizeof word4);
    word4 |= 0xffffu;

    StoreHalf(record, 0x18, 0xffff);
    StoreHalf(record, 0x1a, 0xffff);
    StoreHalf(record, 0x1c, 0xffff);
    StoreHalf(record, 0x28, 0xffff);
    StoreHalf(record, 0x2a, 0xffff);
    StoreHalf(record, 0x2c, 0xffff);
    StoreHalf(record, 0x38, 0xffff);
    StoreHalf(record, 0x3c, 0xffff);
    StoreHalf(record, 0x48, 0xffff);
    StoreHalf(record, 0x4c, 0xffff);
    StoreHalf(record, 0x58, 0xffff);
    StoreHalf(record, 0x5c, 0xffff);

    flags |= 0x01f00000u;
    ::nfs::StoreWord(record, 0x08, flags);
    ::nfs::StoreWord(record, 0x04, word4);
    At<unsigned char>(record, 0x03) = 0x7f;

    unsigned mixed = NFS_OBJ(bss_009C2984);

    StoreHalf(record, 0x06, 0xffff);
    ::nfs::StoreWord(record, 0x78, 0xffffffffu);
    ::nfs::StoreWord(record, 0x11c, 0xffffffffu);

    // Bits 28..30 come from the word at 0x009C2984 shifted up; every other
    // bit stays as it was. The original spells that as xor-and-xor rather
    // than as a mask and an or.
    mixed <<= 28;
    mixed = ((mixed ^ flags) & 0x70000000u) ^ flags;

    const unsigned top = (high & 0xf0000000u) == 0x10000000u ? 0x80000000u : 0u;

    ::nfs::StoreWord(record, 0x08, mixed);
    ::nfs::StoreWord(record, 0x08, top | (mixed & 0x7fffffffu));

    ::nfs::StoreWord(record, 0x13c, 1u);
    ::nfs::StoreWord(record, 0x120, 0xbedfacedu);

    CopyTextInclusive(reinterpret_cast<char*>(record + 0x7c), path);

    // Back to the last separator of the path. The original walks the cursor
    // as an address and compares it unsigned, so a path with no separator
    // leaves it one before the start and the step below names the whole
    // path; that comparison is written here the same way, on the addresses
    // rather than on the pointers, because one before the start is not a
    // pointer C++ will let us hold.
    unsigned cursor = reinterpret_cast<unsigned>(FindTerminator(path));
    const unsigned start = reinterpret_cast<unsigned>(path);
    while (cursor >= start) {
        const char letter = *reinterpret_cast<const char*>(cursor);
        if (letter == '\\' || letter == '/' || letter == ':') {
            break;
        }
        --cursor;
    }
    const char* const component = reinterpret_cast<const char*>(cursor + 1);

    int kind = 0;
    while ((high & (1u << (kind + 28))) == 0 && kind < 4) {
        ++kind;
    }

    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        reinterpret_cast<char*>(record + 0xfc),
        reinterpret_cast<const char*>(NFS_AT(rdata_008C60A8)), kind + 1, component);

    char* at = reinterpret_cast<char*>(record + 0xfd);
    char* const stop = reinterpret_cast<char*>(record + 0x11c);
    char* const fence = reinterpret_cast<char*>(record + 0x108);
    char letter = 0x61;
    while (at < stop) {
        bool keep = false;
        if (letter != 0) {
            letter = *at;
            if (letter != 0) {
                letter = static_cast<char>(letter | 0x20);
                if ((letter >= 0x61 && letter <= 0x7a) ||
                    (letter >= 0x30 && letter <= 0x39)) {
                    keep = true;
                }
            }
        }
        if (!keep) {
            letter = 0;
            if (at >= fence) {
                *at = 0;
                break;
            }
            *at = ' ';
        }
        ++at;
    }

    At<unsigned char>(record, 0x107) = 0;
    At<void*>(SlotTable(), 0x40u + static_cast<unsigned>(slot) * 4u) = record;
    return slot;
}

}  // namespace nfs::audio



namespace nfs::audio {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class Signature>
inline Signature* SlotOf(const void* object, unsigned byteOffset) {
    const unsigned char* const table =
        *reinterpret_cast<const unsigned char* const*>(object);
    Signature* entry;
    __builtin_memcpy(&entry, table + byteOffset, sizeof entry);
    return entry;
}

}  // namespace

// 0x0082E980. Decides which of six states an entry is in, writes the answer
// into the entry at +0x13C, and answers it.
//
// A null entry answers 0 without writing anything. Everything else starts at 1,
// which is written before the first test rather than after it, so a caller that
// reads +0x13C while this is running never sees the old value.
//
// From there the tests are in a fixed order and each can overwrite the last:
//
//   bit 25 of +0x08 set             -- state 3, and nothing further is asked;
//   the signed word at +0x04 below 0 -- the state stays 1 and is answered;
//   otherwise the state becomes 5, and then:
//     +0x11C below zero and slot 0x1C of the helper's table answering non-zero:
//       0x0082FD50 is asked about the entry, and an answer no greater than the
//       low fifteen bits of +0x08 makes it state 4;
//     failing either of those, slot 0x20 with -1 and slot 0x24 with nothing are
//       both asked, and an answer from the second smaller than the first makes
//       it state 2;
//   the signed word at +0x1A at or above zero -- state 6, over any of the above.
//
// The three helper calls are reached with the helper in ecx and nothing taken
// back off the stack: thiscall, with one argument at slot 0x20 and none at the
// other two.
//
// One store is not reproduced: `mov DWORD PTR [ebp+0x8],edx` puts the helper
// into the function's own first argument slot and nothing ever reads it back.
// It is dead in the original and there is nothing for it to be here.
int Classify_82e980(unsigned char* self) {
    if (self == nullptr) {
        return 0;
    }

    ::nfs::StoreWord(self, 0x13c, 1u);
    if ((Read<unsigned>(self, 0x08) & 0x2000000u) != 0) {
        ::nfs::StoreWord(self, 0x13c, 3u);
        return Read<int>(self, 0x13c);
    }

    if (Read<short>(self, 0x04) >= 0) {
        ::nfs::StoreWord(self, 0x13c, 5u);

        bool settled = false;
        void* const helper = Read<void*>(self, 0x12c);

        if (Read<int>(self, 0x11c) < 0) {
            if (SlotOf<int NFS_THISCALL(void*)>(helper, 0x1c)(helper) != 0) {
                const int measured =
                    ::nfs::Named<int(void*)>(&::nfs::audio::QueuedBytes_82fd50)(self);
                if (measured <= int(Read<unsigned>(self, 0x08) & 0x7fffu)) {
                    ::nfs::StoreWord(self, 0x13c, 4u);
                    settled = true;
                }
            }
        }

        if (!settled) {
            const int wanted =
                SlotOf<int NFS_THISCALL(void*, int)>(helper, 0x20)(helper, -1);
            const int held =
                SlotOf<int NFS_THISCALL(void*)>(helper, 0x24)(helper);
            if (held < wanted) {
                ::nfs::StoreWord(self, 0x13c, 2u);
            }
        }

        if (Read<short>(self, 0x1a) >= 0) {
            ::nfs::StoreWord(self, 0x13c, 6u);
        }
    }

    return Read<int>(self, 0x13c);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082c880, nfs::audio::CreateSlotRecord_82c880);
NFS_DIAGNOSTIC_CODE(0x0082c880, nfs::audio::CreateSlotRecord_82c880);
NFS_BIND_CODE(0x0082e980, nfs::audio::Classify_82e980);
NFS_DIAGNOSTIC_CODE(0x0082e980, nfs::audio::Classify_82e980);
