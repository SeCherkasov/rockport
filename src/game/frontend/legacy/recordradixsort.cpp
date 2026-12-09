#include "core/hook.h"
#include "core/original.h"

// 0x005B3850, 305 bytes. thiscall, nothing on the stack, bare `ret`; one
// caller, 0x005BE800. It calls nothing.
//
// A least-significant-byte radix sort of eight-byte records by the four-byte
// key each of them carries at +0x04. The object is its own storage:
//
//   +0x0000  how many records there are
//   +0x0004  the records, up to 0x2000 bytes of them
//   +0x2004  a second array of the same size, the scratch half
//
// Four passes, one per byte of the key, ping-ponging between the two halves.
// Four is even, so the sorted records end up back in the first half, which is
// why the caller never has to be told where they landed.
//
// Two counters of two hundred and fifty six words live in the frame -- the
// original opens 0x810 bytes for them after aligning esp to eight -- and each
// pass fills the first with a histogram of the key byte and the second with
// the running sum of it. MSVC unrolled that running sum five at a time and
// left the last five of two hundred and fifty five additions to the tail of
// the last turn; the loop is written plainly here, because the unrolling says
// nothing that the sum does not.
//
// Two details of the original are worth keeping rather than tidying:
//
//   the byte loop runs to a length in BYTES taken once, before the first pass,
//   from the count as it was then, while the scatter loop re-reads the count
//   out of the object on every single record. Both are reproduced;
//
//   the record is moved as its two words, which is what the eight-byte copy
//   below comes to.
//
// MSVC takes ebp under an ordinary register here -- `push ebp; mov ebp,esp;
// and esp,-8` and then a second `push ebp` among the saved registers -- so
// nothing read through ebp in this body is a frame slot.
//
// Subsystem: not proven. The single caller is not ours and there are no
// callees to go on, so it stays in unknown/.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kRadix = 256u;
constexpr unsigned kRecord = 8u;

// The original clears the histogram with `xor eax,eax; mov ecx,0x100; rep
// stosd` at 0x005B389E. Written as that one instruction because at -O3 a loop
// -- and __builtin_memset with it -- turns into a call to memset, and the original makes
// no call there; the same idiom stands in attrib/container.cpp.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

}  // namespace

// 0x005B3850.
void NFS_THISCALL SortRecordsByKey_5b3850(void* self) {
    const int span = At<int>(self, 0x00) * static_cast<int>(kRecord);
    unsigned char* from = static_cast<unsigned char*>(self) + 0x0004;
    unsigned char* to = static_cast<unsigned char*>(self) + 0x2004;

    for (unsigned pass = 0; pass < 4u; ++pass) {
        unsigned counts[kRadix];
        unsigned offsets[kRadix];
        ZeroWords(counts, kRadix);

        const unsigned char* const keys = from + 4u + pass;
        for (int at = 0; at < span; at += static_cast<int>(kRecord)) {
            ++counts[keys[at]];
        }

        offsets[0] = 0;
        for (unsigned index = 0; index + 1u < kRadix; ++index) {
            offsets[index + 1u] = offsets[index] + counts[index];
        }

        // The count is read out of the object again on every record, exactly
        // as the original reads it.
        for (int index = 0; index < At<int>(self, 0x00); ++index) {
            unsigned char* const record = from + index * kRecord;
            const unsigned slot = offsets[record[4u + pass]]++;
            __builtin_memcpy(to + slot * kRecord, record, kRecord);
        }

        unsigned char* const spent = from;
        from = to;
        to = spent;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b3850, nfs::frontend::SortRecordsByKey_5b3850);
NFS_DIAGNOSTIC_CODE(0x005b3850, nfs::frontend::SortRecordsByKey_5b3850);
