#include "game/containers/natural_run_sort.h"
#include "game/memory/allocation/heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* Alloc_78af00(unsigned size);
}  // namespace nfs::net



// 0x0084C1E0 -- 914 bytes, cdecl, bare `ret`, five stack words, no deliberate
// answer. One caller: 0x0083E480, which pushes (esi, eax, ecx, 4, 0x0083E120)
// at 0x0083E537 and cleans five words with `add esp,0x14`; the very next
// instruction is `xor eax,eax`, so nothing of ours is read back.
//
// Counting from the return address, the arguments are the context at +0x04
// (it goes to the comparison and nowhere else), the array at +0x08, its
// length at +0x0C, one element's size at +0x10, and the comparison at +0x14,
// reached as `call DWORD PTR [esp+0x405C]` with three stack words.
//
// The opening `mov eax,0x402C; call 0x007C94B0` is `_alloca_probe`: it drops
// esp by 0x402C rather than calling anything, and the last word of that is
// the /GS cookie (`mov eax,ds:0x00906980` at 0x0084C1EA, checked by
// 0x007D6CB0 at 0x0084C566) -- compiler guard, left out here for the same
// reason an exception frame is.
//
// The rest of the frame is four buffers laid end to end, and each has a heap
// twin for the sizes that do not fit:
//
//     0x1000  run lengths, one word per run    -- heap (0x0078AF00, count*4)
//     0x1000  element pointers, array A           when the count is 0x400
//     0x1000  element pointers, array B           or more
//     0x1000  one element, for the rotation    -- heap (0x0078AF00, size)
//                                                 when the size is above
//                                                 0x1000
//
// They are kept adjacent here on purpose: the run pass closes its table with
// two zero words written *past* the last run (0x0084C2FC and 0x0084C2FF), and
// on a strictly descending input the number of runs equals the number of
// elements, so those two words land outside the 0x1000 the table was given.
// In the frame they fall into array A's first word, which is what the
// original does; on the heap path they fall past a `count*4` block, which is
// also what the original does. Reproducing the layout is the only way to keep
// both.
//
// Fewer than two elements and nothing at all happens (0x0084C201).
//
// This is a natural merge sort that never moves an element until the very
// end. It works on pointers:
//
//   * the run pass (0x0084C2B0) fills array A with base + i*size and the run
//     table with the length of each stretch the comparison does not call
//     descending -- `<= 0` extends the run, `> 0` starts a new one.
//   * every merge pass (0x0084C320) reads one array and writes the other,
//     picking the source by the parity of the pass count
//     (`mov esi,DWORD PTR [esp+eax*4+0x20]` at 0x0084C329, with the
//     complement two instructions later), and rewrites the run table in place
//     with the merged lengths. `> 0` at 0x0084C3B4 takes from the right run,
//     so equal elements keep their order. A pass ends on a run length of
//     zero, and the passes end when only one run is left (0x0084C439).
//   * the elements themselves are put in order last (0x0084C463), by walking
//     the cycles of the permutation the winning array describes. The element
//     that belongs in the slot is parked in the fourth buffer, the cycle is
//     shifted one place at a time, and each pointer is zeroed as its slot is
//     settled -- which is also what keeps the outer walk from entering a
//     cycle twice. An index is recovered by dividing a pointer's distance
//     from the base by the element size, signed (`cdq; idiv` at 0x0084C493).
//
// A single run skips the merging and the rotation both (`je 0x84C51E` at
// 0x0084C30E): the array is already in order.
//
// The copies are `rep movs` DWORD runs with a byte tail, so they are the
// block form out of core/fill.h.

namespace nfs::containers {
namespace {

// The comparison at [esp+0x14]: cdecl, three stack words, and the answer is
// only ever tested against zero.
using CompareFn = ::nfs::containers::NaturalRunSort::Compare;

// 0x0078AF00 -- cdecl, one stack word. Ours: nfs::net::Alloc_78af00.
using AllocFn = void*(unsigned size);
// 0x0078AF20 -- cdecl, one stack word. Ours: nfs::memory::HeapFree.

constexpr unsigned kBufferBytes = 0x1000u;
constexpr int kInlineLimit = 0x400;  // kBufferBytes / 4 pointers

}  // namespace

void NaturalRunSort::Sort(void* context, void* base, int count, int size,
                              CompareFn* compare) {
    if (count < 2) {
        return;
    }

    // The four frame buffers, back to back as the original lays them out.
    alignas(4) unsigned char frame[4 * kBufferBytes];
    int* const inlineRuns = reinterpret_cast<int*>(frame);
    unsigned char* const inlinePark = frame + 3 * kBufferBytes;

    int* runs;
    void** even;
    void** odd;
    if (count < kInlineLimit) {
        runs = inlineRuns;
        even = reinterpret_cast<void**>(frame + kBufferBytes);
        odd = reinterpret_cast<void**>(frame + 2 * kBufferBytes);
    } else {
        const unsigned words = static_cast<unsigned>(count) * 4u;
        runs = static_cast<int*>(::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(words));
        even = static_cast<void**>(::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(words));
        odd = static_cast<void**>(::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(words));
    }

    unsigned char* park;
    if (size > static_cast<int>(kBufferBytes)) {
        park = static_cast<unsigned char*>(::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(
            static_cast<unsigned>(size)));
    } else {
        park = inlinePark;
    }

    // The run pass.
    unsigned char* walk = static_cast<unsigned char*>(base);
    unsigned char* const end = walk + count * size;

    void** cursor = even;
    *cursor = walk;
    walk += size;

    int* run = runs;
    *run = 1;

    while (walk != end) {
        if (compare(context, *cursor, walk) <= 0) {
            *run += 1;
        } else {
            ++run;
            *run = 1;
        }
        ++cursor;
        *cursor = walk;
        walk += size;
    }

    ++run;
    run[0] = 0;
    run[1] = 0;

    if (runs[1] == 0) {
        // One run, and the pointers already say what the elements say.
        if (runs != inlineRuns) {
            ::nfs::memory::HeapFree(runs);
            ::nfs::memory::HeapFree(even);
            ::nfs::memory::HeapFree(odd);
        }
        if (park != inlinePark) {
            ::nfs::memory::HeapFree(park);
        }
        return;
    }

    int passes = 0;
    do {
        void** const source = (passes & 1) != 0 ? odd : even;
        void** out = (passes & 1) != 0 ? even : odd;

        int* write = runs;
        const int* lengths = runs + 1;

        int leftLength = runs[0];
        void** left = source;
        void** rightStart = source + leftLength;
        void** right = rightStart;
        int rightLength = *lengths;
        ++lengths;
        void** pairEnd = rightStart + rightLength;

        while (leftLength != 0) {
            for (;;) {
                if (left == rightStart) {
                    if (right == pairEnd) {
                        break;
                    }
                    *out++ = *right++;
                } else if (right == pairEnd) {
                    *out++ = *left++;
                } else if (compare(context, *left, *right) > 0) {
                    *out++ = *right++;
                } else {
                    *out++ = *left++;
                }
            }

            *write = leftLength + rightLength;
            ++write;

            leftLength = lengths[0];
            rightLength = lengths[1];
            lengths += 2;

            left = pairEnd;
            rightStart = pairEnd + leftLength;
            right = rightStart;
            pairEnd = rightStart + rightLength;
        }

        write[0] = 0;
        write[1] = 0;
        ++passes;
    } while (runs[1] != 0);

    // Putting the elements where the pointers say.
    void** const order = (passes & 1) != 0 ? odd : even;
    unsigned char* const first = static_cast<unsigned char*>(base);

    for (int index = 0; index < count; ++index) {
        if (order[index] == nullptr) {
            continue;
        }

        ::nfs::CopyBlock(park, order[index], static_cast<unsigned>(size));

        int slot = index;
        int from = static_cast<int>(
            (static_cast<unsigned char*>(order[slot]) - first) / size);

        while (from != index) {
            ::nfs::CopyBlock(order[slot], order[from],
                             static_cast<unsigned>(size));
            order[slot] = nullptr;
            slot = from;
            from = static_cast<int>(
                (static_cast<unsigned char*>(order[slot]) - first) / size);
        }

        ::nfs::CopyBlock(order[slot], park, static_cast<unsigned>(size));
        order[slot] = nullptr;
    }

    if (runs != inlineRuns) {
        ::nfs::memory::HeapFree(runs);
        ::nfs::memory::HeapFree(even);
        ::nfs::memory::HeapFree(odd);
    }
    if (park != inlinePark) {
        ::nfs::memory::HeapFree(park);
    }
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x0084c1e0, nfs::containers::NaturalRunSort::Sort);
NFS_DIAGNOSTIC_CODE(0x0084c1e0, nfs::containers::NaturalRunSort::Sort);
