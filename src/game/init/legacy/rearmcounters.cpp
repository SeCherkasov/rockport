#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/sequencer/event_sequencer.h"

namespace nfs::init {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006276A0. The three cursors at +0x04, +0x08 and +0x0C moved by the same
// delta, each only if it is set. An unset first cursor stops the walk outright;
// an unset second one is stepped over and the third still moved.
void NFS_THISCALL SlideCursors(void* self, unsigned delta) {
    unsigned first = At<unsigned>(self, 0x4);
    if (first == 0u) {
        return;
    }
    At<unsigned>(self, 0x4) = first + delta;

    const unsigned second = At<unsigned>(self, 0x8);
    if (second != 0u) {
        At<unsigned>(self, 0x8) = second + delta;
    }

    const unsigned third = At<unsigned>(self, 0xc);
    if (third != 0u) {
        At<unsigned>(self, 0xc) = third + delta;
    }
}

// 0x006342C0. Which of the records held from +0x08 carries the smallest reading
// at +0x08 of its own. The ceiling starts at 999999 and a record at or above it
// is passed over, so an array of records all at the ceiling answers -1 the same
// as an empty one.
int NFS_THISCALL SmallestHeld(void* self) {
    const int count = At<int>(self, 0x4);
    int best = -1;
    unsigned smallest = 0xf423fu;
    for (int index = 0; index < count; ++index) {
        const void* const record = At<const void*>(self, 0x8 + index * 0x4u);
        const unsigned reading = At<unsigned>(record, 0x8);
        if (reading < smallest) {
            smallest = reading;
            best = index;
        }
    }
    return best;
}

// 0x00649040. One sixteen-byte row of the array at +0x24 copied out. The two
// readings in the middle go through the coprocessor and the two words at the
// ends go as words, which is the original's own choice and not ours: a word
// carried through the coprocessor comes out quiet where it went in signalling.
// Both readings are taken before either is put down, so the row and the place
// it is copied to may overlap.
void NFS_THISCALL CopyRow(void* self, void* into, unsigned index) {
    const char* const row =
        At<const char*>(self, 0x24) + index * 0x10u;

    const float first = At<float>(row, 0x4);
    const float second = At<float>(row, 0x8);
    const unsigned head = At<unsigned>(row, 0x0);
    const unsigned tail = At<unsigned>(row, 0xc);

    At<float>(into, 0x4) = first;
    ::nfs::StoreWord(into, 0x0, head);
    At<float>(into, 0x8) = second;
    ::nfs::StoreWord(into, 0xc, tail);
}

// 0x00649A40. The record at +0x08 of every sixteen-byte entry of the array at
// +0x20 cleared. The count is three more than the half-word at +0x1C, and both
// it and the array base are read afresh on every turn, exactly as the original
// reads them.
void NFS_THISCALL ClearEntryRecords(void* self) {
    if (static_cast<int>(At<unsigned short>(self, 0x1c)) + 3 <= 0) {
        return;
    }
    unsigned step = 0u;
    int index = 0;
    do {
        char* const entries = At<char*>(self, 0x20);
        At<unsigned>(entries, step + 0x8) = 0u;
        ++index;
        step += 0x10u;
    } while (index < static_cast<int>(At<unsigned short>(self, 0x1c)) + 3);
}
NFS_BIND_CODE(0x006276a0, nfs::init::SlideCursors);
NFS_DIAGNOSTIC_CODE(0x006276a0, nfs::init::SlideCursors);
NFS_BIND_CODE(0x006342c0, nfs::init::SmallestHeld);
NFS_DIAGNOSTIC_CODE(0x006342c0, nfs::init::SmallestHeld);
NFS_BIND_CODE(0x00649040, nfs::init::CopyRow);
NFS_DIAGNOSTIC_CODE(0x00649040, nfs::init::CopyRow);
NFS_BIND_CODE(0x00649a40, nfs::init::ClearEntryRecords);
NFS_DIAGNOSTIC_CODE(0x00649a40, nfs::init::ClearEntryRecords);

}  // namespace nfs::init
