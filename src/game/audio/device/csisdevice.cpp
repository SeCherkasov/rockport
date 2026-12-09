#include "game/thread/semaphore.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/thread/original_data/objects.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// The tail of the image, 0x00833000..0x00836700: a self-contained library the
// linker put after everything else. Three groups live here and this file takes
// what is safe to take from each.
//
// The first is a table walker over records the game keeps at 0x009C2C28 and
// 0x009C3218 -- headers whose second byte is a slot count, entries of a stride
// the record itself names, spans read big-endian out of two bytes at a time.
// Most of that family is out of reach: MSVC handed those functions their
// arguments in esi, edi and ebx, and no attribute of ours can promise a
// register the compiler treats as callee-saved. What is left here arrives on
// the stack or in the three registers regparm knows.
//
// The second is a 192-bit counter at 0x0090D270 with its seed. It is the
// source the picker at 0x008346FF draws from, and it is pure arithmetic on six
// words -- add with carry spelled by MSVC as `sbb`/`neg`, and a carry chain
// through the low word's wrap written as five `inc`s in a row.
//
// The third is a set of small accessors over a record whose selector sits at
// +0x58 and whose flags sit at +0x5C, +0x70 and +0x8E9. They are what the
// original left of an inlined class: no frame, arguments in eax and ecx, and
// nothing in the image referring to them by address at all.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Win32 through the game's own import slots, the way locks.cpp reaches them:
// the address make consts sees is then the address the original names.
using SectionFn  = int NFS_STDCALL(void*);
using PriorityFn = int NFS_STDCALL(void*, int);

}  // namespace

// ------------------------------------------------------------- record table

// 0x008349D8. The entry of a record by index, or nothing when the index is at
// or past the count at +0x5. The stride is the low seven bits of the byte at
// +0x4 plus two, and the entries begin at +0xE. The count comparison is
// signed: a negative index answers with the entry before the first, which is
// what the original does.
void* EntryAt_8349d8(void* record, int index) {
    unsigned char* const base = static_cast<unsigned char*>(record);
    if (index >= static_cast<int>(At<unsigned char>(base, 0x5))) {
        return nullptr;
    }
    unsigned const stride = (At<unsigned char>(base, 0x4) & 0x7fu) + 2u;
    return base + 0xe + stride * static_cast<unsigned>(index);
}

// 0x008349FA. The span an index covers, written into the two words the caller
// hands over. Entries begin at +0xC here, not at +0xE, and each starts with a
// big-endian sixteen-bit position. The position is scaled by the byte at +0x7
// plus one, taken up by eight bits. The end of the last entry is not the next
// entry's position -- there is none -- but the word at +0x8 of the record.
// Answers one when it wrote anything, zero when the index is out of range.
namespace {
using SpanWord = unsigned __attribute__((may_alias));
using SpanHalf = unsigned short __attribute__((may_alias));

unsigned SpanByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}

// The high reply word explicitly carries the EDX observed by BudgetLoad.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SpanReplyIncoming(volatile SpanWord* input, unsigned incomingEdx) {
    const unsigned base = input[0];
    const int count = static_cast<int>(SpanByte(base + 5u));
    const unsigned indexBits = input[1];
    const int index = __builtin_bit_cast(int, indexBits);
    if (index >= count) return static_cast<unsigned long long>(incomingEdx) << 32;

    const unsigned strideByte = SpanByte(base + 4u);
    const unsigned scaleByte = SpanByte(base + 7u);
    const unsigned stride = (strideByte & 0x7fu) + 2u;
    const unsigned scale = (scaleByte + 1u) << 8;
    const unsigned entryIndex = input[1];
    const unsigned entry = base + 12u + stride * entryIndex;
    const unsigned next = entry + stride;
    const unsigned firstHigh = SpanByte(entry);
    const unsigned firstLow = SpanByte(entry + 1u);
    const unsigned first = (firstHigh << 8) + firstLow;
    const int nextIndex = __builtin_bit_cast(int, input[1] + 1u);
    const int currentCount = static_cast<int>(SpanByte(base + 5u));
    const unsigned low = first * scale;

    unsigned high;
    if (nextIndex < currentCount) {
        const unsigned nextHigh = SpanByte(next);
        const unsigned nextLow = SpanByte(next + 1u);
        high = (nextHigh << 8) + nextLow;
    } else {
        high = *reinterpret_cast<const volatile SpanHalf*>(base + 8u);
    }
    high *= scale;

    auto* const start = reinterpret_cast<volatile SpanWord*>(input[2]);
    *start = low;
    // Publishing start may change the original fourth argument word.
    auto* const length = reinterpret_cast<volatile SpanWord*>(input[3]);
    *length = high - low;
    return (static_cast<unsigned long long>(low) << 32) | 1u;
}
} // namespace

// Four original cdecl argument cells remain borrowed; the incoming EDX is
// captured before calling ordinary C++. Its explicit EDX:EAX reply survives RET0.
__attribute__((naked, noipa)) int Span_8349fa(void*, int, unsigned*, unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&SpanReplyIncoming) : "memory");
}

// 0x00834AD8. A byte out of the block that follows the record's head. The head
// is the byte at +0x6 doubled, plus three, rounded down to a multiple of four;
// the block's rows are three bytes wide and start twelve bytes into it.
unsigned ByteAt_834ad8(void* record, int index) {
    unsigned char* const base = static_cast<unsigned char*>(record);
    unsigned const head = (At<unsigned char>(base, 0x6) * 2u + 3u) & ~3u;
    return base[head + static_cast<unsigned>(index) * 3u + 0xc];
}



// ----------------------------------------------------------------- counter

// 0x0083458F. One step of the counter at 0x0090D270: six words, most
// significant first, of which the last is a plain tally and the rest are a
// running sum that folds the lower words into the higher ones.
//
// The addition is spelled without adc: MSVC compares the sum against one of the
// addends and turns the borrow into a one with `sbb`/`neg`. Adding the carry
// into the addend before the sum is not a hazard even when that addend is all
// ones -- the comparison is against the addend as it was, so the wrap shows up
// as a sum below it and the carry survives.
//
// The tally is raised last, and its wrap to zero carries through four more
// words with the answer itself as the fifth. The answer is the head word after
// the fold, before that carry unless the carry reaches it.
unsigned Advance_83458f() {
    unsigned& head = NFS_OBJ(data_0090D270);
    unsigned& second = NFS_OBJ(data_0090D274);
    unsigned& third = NFS_OBJ(data_0090D278);
    unsigned& fourth = NFS_OBJ(data_0090D27C);
    unsigned& fifth = NFS_OBJ(data_0090D280);
    unsigned& tally = Global<unsigned>(NFS_AT(data_0090D284));

    unsigned const was_fifth = fifth;
    unsigned const was_tally = tally;
    unsigned sum = was_fifth + was_tally;
    unsigned carry = (sum < was_tally || sum < was_fifth) ? 1u : 0u;

    unsigned const was_fourth = fourth;
    fifth = sum;
    sum += was_fourth + carry;
    carry = (sum < was_fourth) ? 1u : 0u;

    unsigned const was_third = third;
    fourth = sum;
    sum += was_third + carry;
    carry = (sum < was_third) ? 1u : 0u;

    unsigned const was_second = second;
    third = sum;
    sum += was_second + carry;
    carry = (sum < was_second) ? 1u : 0u;

    second = sum;
    sum += carry;
    head += sum;

    unsigned answer = head;
    if (++tally == 0 && ++fifth == 0 && ++fourth == 0 && ++third == 0
        && ++second == 0) {
        ++answer;
        head = answer;
    }
    return answer;
}

// 0x00834630. Seed the same six words from one value, each word the one before
// it plus or minus a constant. Nothing in the image reaches this address by a
// call or by a word of data, and the value arrives in eax with the stack
// untouched -- which is regparm(3) with a single argument.
void NFS_REGPARM3 Seed_834630(unsigned seed) {
    unsigned value = seed + 0xf22d0e56u;
    NFS_OBJ(data_0090D270) = value;
    value -= 0x69fbe76du;
    NFS_OBJ(data_0090D274) = value;
    value += 0x3df3b646u;
    NFS_OBJ(data_0090D278) = value;
    value += 0x40dde76du;
    NFS_OBJ(data_0090D27C) = value;
    value -= 0x68cd851fu;
    NFS_OBJ(data_0090D280) = value;
    value += 0xd1a9fbe7u;
    Global<unsigned>(NFS_AT(data_0090D284)) = value;
}

// -------------------------------------------------------------- thread side

// 0x00834F6A. Build the object at this out of one handle: both words are
// cleared and a three-field request is put together on the stack for
// 0x00834E12, which reads the handle at its front and a name five bytes in.
// The name is empty here, so the semaphore the creator asks for is a nameless
// one. The block itself is the answer.
void* NFS_THISCALL Construct_834f6a(void* self, void* handle) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;

    unsigned char request[0x18];
    At<unsigned char>(request, 0x5) = 0;
    At<void*>(request, 0x0) = handle;
    At<unsigned char>(request, 0x4) = 1;

    ::nfs::thread::Semaphore::Open(static_cast<::nfs::thread::Semaphore*>(self), reinterpret_cast<const ::nfs::thread::SemaphoreDescription*>(request));
    return self;
}

// ------------------------------------------------------- selector accessors

// 0x00835910. The word the selector at +0x58 picks out of the array at +0x18.
// Nothing in the image names this address; the object arrives in eax.
unsigned NFS_REGPARM3 Selected_835910(void* self) {
    unsigned const index = At<unsigned>(self, 0x58);
    return At<unsigned>(self, 0x18 + static_cast<int>(index * 4u));
}

// 0x00835980. Arm the object: state two, the value the caller named, and the
// flag at +0x8E9 down. The object arrives in eax and the value in ecx, so the
// middle argument of regparm(3) is there only to put the value where the
// original expects it.
void NFS_REGPARM3 Arm_835980(void* self, unsigned /*unused_edx*/, unsigned value) {
    At<unsigned>(self, 0x5c) = 2;
    At<unsigned>(self, 0x60) = value;
    At<unsigned char>(self, 0x8e9) = 0;
}

// 0x00835AC0. Take a request in. The flag lands at +0x8E9 first and a zero one
// ends the call there; otherwise 0x84 bytes of table are copied to +0x100 when
// the caller passed one, and the three words at +0x70 are set. The copy is the
// original's `rep movsl` for the same reason the fill above is.
void Configure_835ac0(void* self, const void* table, unsigned char enabled,
                      unsigned first, unsigned second) {
    At<unsigned char>(self, 0x8e9) = enabled;
    if (enabled == 0) {
        return;
    }
    if (table != nullptr) {
        void* destination = static_cast<unsigned char*>(self) + 0x100;
        const void* source = table;
        unsigned words = 0x21;
        __asm__ volatile("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(words)
                         :
                         : "memory");
    }
    At<unsigned>(self, 0x70) = 0;
    At<unsigned>(self, 0x74) = first;
    At<unsigned>(self, 0x78) = second;
}

// 0x00835B10. Put the byte at +0x3C8 down and answer its address -- the
// original leaves the address in eax rather than the object.
void* ClearFlag_835b10(void* self) {
    unsigned char* const slot = static_cast<unsigned char*>(self) + 0x3c8;
    *slot = 0;
    return slot;
}

// 0x00835B70. Fill the caller's six-word block: cleared first and then three of
// the words written over with the two at +0x188 of the object and the address
// of the buffer behind them. The block is the answer.
void* Snapshot_835b70(void* self, void* out) {
    At<unsigned>(out, 0x00) = 0;
    At<unsigned>(out, 0x04) = 0;
    At<unsigned>(out, 0x08) = 0;
    At<unsigned>(out, 0x0c) = 0;
    ::nfs::StoreWord<unsigned>(out, 0x10, 0);
    At<unsigned>(out, 0x14) = 0;
    At<unsigned>(out, 0x08) = At<unsigned>(self, 0x188);
    At<unsigned>(out, 0x0c) = At<unsigned>(self, 0x18c);
    At<void*>(out, 0x10) = static_cast<unsigned char*>(self) + 0x190;
    return out;
}

// 0x00835BD0. Record a request at +0x70. An armed object -- flag at +0x8E9 up
// -- ignores a zero second word outright. A request that names the value the
// selector already points at, and only while the state at +0x5C is not one, is
// recorded as -1 and the other two words are left alone; everything else goes
// in as it came.
//
// Three of the four arguments are in registers and the fourth on the stack,
// which the caller takes back itself.
void NFS_REGPARM3 Request_835bd0(void* self, unsigned second, unsigned first,
                                 unsigned third) {
    if (At<unsigned char>(self, 0x8e9) == 1 && second == 0) {
        return;
    }
    if (At<unsigned>(self, 0x5c) != 1) {
        unsigned const index = At<unsigned>(self, 0x58);
        if (At<unsigned>(self, 0x18 + static_cast<int>(index * 4u)) == first) {
            At<unsigned>(self, 0x70) = 0xffffffffu;
            return;
        }
    }
    At<unsigned>(self, 0x70) = first;
    At<unsigned>(self, 0x74) = second;
    At<unsigned>(self, 0x78) = third;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008349d8, nfs::audio::EntryAt_8349d8);
NFS_DIAGNOSTIC_CODE(0x008349d8, nfs::audio::EntryAt_8349d8);
NFS_BIND_CODE(0x008349fa, nfs::audio::Span_8349fa);
NFS_DIAGNOSTIC_CODE(0x008349fa, nfs::audio::Span_8349fa);
NFS_BIND_CODE(0x00834ad8, nfs::audio::ByteAt_834ad8);
NFS_DIAGNOSTIC_CODE(0x00834ad8, nfs::audio::ByteAt_834ad8);
NFS_BIND_CODE(0x0083458f, nfs::audio::Advance_83458f);
NFS_DIAGNOSTIC_CODE(0x0083458f, nfs::audio::Advance_83458f);
NFS_BIND_CODE(0x00834630, nfs::audio::Seed_834630);
NFS_DIAGNOSTIC_CODE(0x00834630, nfs::audio::Seed_834630);
NFS_BIND_CODE(0x00834f6a, nfs::audio::Construct_834f6a);
NFS_DIAGNOSTIC_CODE(0x00834f6a, nfs::audio::Construct_834f6a);
NFS_BIND_CODE(0x00835910, nfs::audio::Selected_835910);
NFS_DIAGNOSTIC_CODE(0x00835910, nfs::audio::Selected_835910);
NFS_BIND_CODE(0x00835980, nfs::audio::Arm_835980);
NFS_DIAGNOSTIC_CODE(0x00835980, nfs::audio::Arm_835980);
NFS_BIND_CODE(0x00835ac0, nfs::audio::Configure_835ac0);
NFS_DIAGNOSTIC_CODE(0x00835ac0, nfs::audio::Configure_835ac0);
NFS_BIND_CODE(0x00835b10, nfs::audio::ClearFlag_835b10);
NFS_DIAGNOSTIC_CODE(0x00835b10, nfs::audio::ClearFlag_835b10);
NFS_BIND_CODE(0x00835b70, nfs::audio::Snapshot_835b70);
NFS_DIAGNOSTIC_CODE(0x00835b70, nfs::audio::Snapshot_835b70);
NFS_BIND_CODE(0x00835bd0, nfs::audio::Request_835bd0);
NFS_DIAGNOSTIC_CODE(0x00835bd0, nfs::audio::Request_835bd0);
