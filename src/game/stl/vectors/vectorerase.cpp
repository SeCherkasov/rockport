#include "core/hook.h"
#include "core/original.h"

// Remaining vector<pair>::erase(first, last) entries. Simulation object lists
// use ObjectEntryList::Erase instead.
//
// One hundred and fifty-one bytes, instruction for instruction the same in all
// native copies -- same registers, same spill slots, same offsets. MSVC 7.1 built the
// template once per translation unit and never folded the copies.
//
// The vector holds eight-byte elements and keeps its data pointer at +0x04 and
// its element count at +0x0c. Neither the capacity at +0x08 nor the allocator
// word at +0x00 is touched here: erasing a range only moves the tail down and
// shortens the count, so the buffer stays where it is.
//
// Two shapes in the original are kept as written rather than tidied away.
//
// The original reloads `data` and `count` on every turn of the loop instead of
// holding them in registers -- nothing inside the loop writes either one, so
// the reload is a codegen artefact and the bound is the same value every time.
// It is spelled here as a bound computed once.
//
// The `if (dest != nullptr)` guard is real, though: the original adds the data
// pointer to the running byte offset and jumps over the two-word copy when the
// sum is zero. That can only happen with a null buffer at index zero, which the
// count test above already rules out, but it costs nothing to keep and the
// alternative is to claim a branch is dead on reasoning the original did not
// trust.

namespace nfs::stl {

struct Pair {
    unsigned low;
    unsigned high;
};

struct PairVector {
    unsigned allocator;  // +0x00
    Pair* data;          // +0x04
    unsigned capacity;   // +0x08
    unsigned count;      // +0x0c
};

Pair* NFS_THISCALL EraseRange(PairVector* self, Pair* first, Pair* last) {
    if (first == last) {
        return first;
    }

    const unsigned erased = static_cast<unsigned>(last - first);
    const unsigned index = static_cast<unsigned>(first - self->data);
    const unsigned tail = self->count - erased - index;

    for (unsigned step = 0; step < tail; ++step) {
        Pair* const dest = self->data + index + step;
        if (dest != nullptr) {
            *dest = self->data[index + erased + step];
        }
    }

    self->count -= erased;
    // The original answers with the tail end when the erased range reached it,
    // and with `first` otherwise; both are the same address in that case.
    return self->data + (index >= self->count ? self->count : index);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0041c130, nfs::stl::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041c130, nfs::stl::EraseRange);
NFS_BIND_CODE(0x004c0280, nfs::stl::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c0280, nfs::stl::EraseRange);
NFS_BIND_CODE(0x004eabd0, nfs::stl::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004eabd0, nfs::stl::EraseRange);
NFS_BIND_CODE(0x004eadf0, nfs::stl::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004eadf0, nfs::stl::EraseRange);
