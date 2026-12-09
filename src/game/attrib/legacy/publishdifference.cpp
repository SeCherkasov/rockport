// 0x00596BC0 -- one slot given either a measured difference or a fixed pair.

#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005DBED0 -- thiscall, one stack argument, `ret 0x4`, and the whole of it
// is `this + index * 0x194 + 0x18`: the record of one entrant.
using EntrantFn = void* NFS_THISCALL(void* session, unsigned index);

// 0x005FFFD0 and 0x006000A0 -- thiscall, one stack argument, `ret 0x4`, the
// answer on the register stack. Both open on the same per-entrant float at
// +0x19BC of the session object.
//
// The type is `long double` because the answer arrives in st(0) at its full
// width and the original treats the two differently: the first is put through
// a four-byte slot at 0x00596BEE and read back narrow, the second is
// subtracted from where it lies (0x00596C04) and never narrowed at all.
using MeasureFn = long double NFS_THISCALL(void* session, unsigned index);

// 0x005963A0 and 0x005961D0 -- thiscall, eight bytes of stack arguments,
// `ret 0x8`, both framed for exceptions. The second word of each is written
// as a literal and nothing in the body says what it stands for, so it is
// carried across as the word it is rather than named a type it may not have.
using PublishMeasuredFn = void NFS_THISCALL(void* slot, float value,
                                            unsigned second);
using PublishFixedFn = void NFS_THISCALL(void* slot, unsigned first,
                                         unsigned second);

// The session object, and the entrant index the object carries.
constexpr auto kSessionAt = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr unsigned kIndexAt = 0x1d4u;

// The slot: twenty-four bytes an entrant, starting at +0x2C (0x00596C1A).
void* SlotOf(void* self, unsigned index) {
    return static_cast<unsigned char*>(self) + index * 24u + 0x2cu;
}

}  // namespace

// 0x00596BC0, thiscall, no stack arguments, bare `ret`.
//
// The entrant's record decides which of the two happens: a field of it at
// +0x28 below two, and the slot is given a pair of literals; at two or above,
// the slot is given the difference of the two measurements, and the same
// literal 0x4121E8C4 rides along either way.
//
// The comparison at 0x00596BD6 is signed.
void NFS_THISCALL PublishDifference_596bc0(void* self) {
    void* const session = Global<void*>(NFS_LOCATION_ADDRESS(kSessionAt));
    void* const entrant = ::nfs::Named<EntrantFn>(&::nfs::race::RecordAt_5dbed0)(
        session, At<unsigned>(self, kIndexAt));

    if (At<int>(entrant, 0x28) < 2) {
        void* const slot = SlotOf(self, At<unsigned>(self, kIndexAt));
        ::nfs::Named<PublishFixedFn>(&::nfs::frontend::AddLine_5961d0)(slot, 0x4121e8c4u,
                                                   0x0fc1bf40u);
        return;
    }

    // The slot at 0x00596BEE: the first measurement is narrowed to four bytes
    // and read back, so the subtraction below is of a rounded value from an
    // unrounded one, exactly as the original has it.
    volatile float rounded = static_cast<float>(
        ::nfs::CodeAt<MeasureFn>(0x005fffd0u)(Global<void*>(NFS_LOCATION_ADDRESS(kSessionAt)),
                                              At<unsigned>(self, kIndexAt)));

    const long double whole = ::nfs::CodeAt<MeasureFn>(0x006000a0u)(
        Global<void*>(NFS_LOCATION_ADDRESS(kSessionAt)), At<unsigned>(self, kIndexAt));

    const float difference = static_cast<float>(whole - rounded);

    void* const slot = SlotOf(self, At<unsigned>(self, kIndexAt));
    ::nfs::CodeAt<PublishMeasuredFn>(0x005963a0u)(slot, difference,
                                                  0x4121e8c4u);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00596bc0, nfs::attrib::PublishDifference_596bc0);
NFS_DIAGNOSTIC_CODE(0x00596bc0, nfs::attrib::PublishDifference_596bc0);
