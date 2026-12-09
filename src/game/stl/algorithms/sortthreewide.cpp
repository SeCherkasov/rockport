#include "core/field.h"
#include "game/sim/listener_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::stl {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

// The three-way sort at 0x006DA160 compares two words as one unsigned
// sixty-four-bit number: the high half at +0x04 first, the low half at +0x00
// to settle a tie. Both comparisons are unsigned in the original.
inline bool WideBelow(const void* first, const void* second) {
    const unsigned firstHigh = At<unsigned>(first, 0x4);
    const unsigned secondHigh = At<unsigned>(second, 0x4);
    if (firstHigh != secondHigh) {
        return firstHigh < secondHigh;
    }
    return At<unsigned>(first, 0x0) < At<unsigned>(second, 0x0);
}

inline void SwapWide(void* first, void* second) {
    const unsigned firstLow = At<unsigned>(first, 0x0);
    const unsigned firstHigh = At<unsigned>(first, 0x4);
    At<unsigned>(first, 0x0) = At<unsigned>(second, 0x0);
    At<unsigned>(first, 0x4) = At<unsigned>(second, 0x4);
    At<unsigned>(second, 0x0) = firstLow;
    At<unsigned>(second, 0x4) = firstHigh;
}

}  // namespace

// 0x006DA160. Three sixty-four-bit values put in order by a network of three
// exchanges. The original works through pointers and never copies a whole
// value to the stack.
void SortThreeWide_6da160(void* first, void* second, void* third) {
    if (WideBelow(second, first)) {
        SwapWide(first, second);
    }
    if (WideBelow(third, second)) {
        SwapWide(second, third);
    }
    if (WideBelow(second, first)) {
        SwapWide(first, second);
    }
}

// 0x006F0510. The records of a run that do NOT answer to both keys copied on,
// sixteen bytes to the record, and the end of what was written laid down
// through the first pointer. A key that is not set answers to everything --
// the same rule 0x006E8CD0 reads the other way about.
__attribute__((naked)) void SelectUnmatched_6f0510(void**, const void*, const void*, void*, const void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&sim::ListenerRecordRange::CompactArguments));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006da160, nfs::stl::SortThreeWide_6da160);
NFS_DIAGNOSTIC_CODE(0x006da160, nfs::stl::SortThreeWide_6da160);
NFS_BIND_CODE(0x006f0510, nfs::stl::SelectUnmatched_6f0510);
NFS_DIAGNOSTIC_CODE(0x006f0510, nfs::stl::SelectUnmatched_6f0510);
