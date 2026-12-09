#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/smackable_physics_object.h"

namespace nfs::car {
bool NFS_THISCALL IsAboveGround_669fb0(void* self);;
using IsAboveGround_669fb0Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// Remaining members at 0x0066A170 and 0x0066A200. The adjacent timed
// drain now belongs to SmackablePhysicsObject.
//
// What ties them together is the object's own layout, and all three prove it
// the same way.  The attribute owner is at +0xD0: every one of them reaches
// the database with `lea ecx,[esi+0xd0]`, which is where a CollectionHandle
// begins -- twenty bytes, so it ends exactly where the float at +0xE4 starts.
// A second object of its own with a vtable sits at +0x2C, and all three call
// into it.  The floats at +0xF0, +0xF4 and +0xF8 are counters the first two
// wind down and up.
//
// None of the three keys resolves against the name table, so nothing here is
// named after an attribute; each body is named after what it was read to do.
//
// Every float comparison in the file is a separate reading of its own flag
// test, because MSVC 7.1 does not spell them alike and the difference decides
// where a NaN goes:
//
//   * `test ah,0x41` with `jne` is a plain jump on ZF, and both bits clear is
//     "greater" alone -- so the fall-through is a strict `>` and a NaN takes
//     the jump;
//   * `test ah,0x41` with `jp` goes by parity instead, and "greater" and
//     "unordered" share it -- so the fall-through is `<=`, false on a NaN;
//   * `test ah,0x5` with `jnp` leaves only an ordered "less" on the jump, so
//     the jump is a plain `<`.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A slot of a real vtable: the object's first word is the table, and the
// object goes in ecx.  Both indirections are in the original at every one of
// these call sites (`mov edx,[esi]` then `call [edx+N]`), which is what says
// the table is a vtable and not a flat array of pointers.
template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0x00u), offset);
}

// Slot +0x54 of the object at +0x2C: answers another object, no arguments.
using PickFn = void* NFS_THISCALL(void* self);

// Slot +0x08 of the same: no arguments, the answer is dropped.
using RestartFn = void NFS_THISCALL(void* self);

// Slot +0x60 of the same: answers a word the reader below is asked about.
using IdentifyFn = unsigned NFS_THISCALL(void* self);

// Slot +0x14 of the same object: no arguments, answers on the register stack.
using MeasureFn = long double NFS_THISCALL(void* self);

// Slot +0x60 of the object held at +0x104: no arguments.
using DisposeFn = void NFS_THISCALL(void* self);

// Slot +0x04 of the sub-object at +0xB4: no arguments, answers a byte.
using AskFn = unsigned char NFS_THISCALL(void* self);

// 0x00669FB0 -- not restored.  Thiscall, no stack arguments, bare `ret`,
// answers in al.
using GateFn = bool NFS_THISCALL (void* self);

// 0x006ED550 -- not restored.  Cdecl, one stack argument (`add esp,0x4` at
// 0x0066A23C), bare `ret`; the answer is left on the register stack, so it is
// taken at its full width and rounded here, where the original's `fstp`
// rounds it.
using LookUpFn = long double(unsigned identity);

}  // namespace

// 0x0066A170, thiscall, one stack argument, `ret 0x4`, answers nothing.
//
// Adds the step it is given to the counter at +0xF8 and, once the counter has
// reached one, lets go of whatever is held at +0x104 and restarts the object
// at +0x2C.
//
// Two gates come first.  The byte attribute 0xBEE139F1 of the handle at +0xD0
// stops the whole body when it is set -- the shared default of width one
// stands in when the attribute is missing, and reads as zero, so a missing
// attribute does not stop anything.  Then 0x00669FB0 is asked, and a yes there
// clears the counter and leaves.
//
// The comparison is decided on the unrounded sum: `fst DWORD PTR [esi+0xf8]`
// at 0x0066A1AD writes the rounded sum into the field and keeps the wide one
// on the register stack for the `fcomp` two instructions later.  The two are
// written apart here for that reason.
//
// `test ah,0x5` with `jnp` at 0x0066A1BE leaves only an ordered "less" on the
// jump, so the early way out is `sum < 1.0f` and a NaN sum carries on.
//
// The counter is cleared with a whole word at 0x0066A1F0 and read as a float
// everywhere else, so the clearing goes through StoreWord.
void NFS_THISCALL AccumulateUntilOne_66a170(void* self, float step) {
    const void* gate = GetValuePtr(
        static_cast<unsigned char*>(self) + 0xd0u, 0xbee139f1u, 0);
    if (gate == nullptr) { gate = DefaultValuePtr(1); }
    if (*static_cast<const unsigned char*>(gate) != 0) { return; }

    if (::nfs::Named<::nfs::car::IsAboveGround_669fb0Fn>(&::nfs::car::IsAboveGround_669fb0)(self) != 0) {
        StoreWord(self, 0xf8u, 0u);
        return;
    }

    const long double sum =
        static_cast<long double>(step) + At<float>(self, 0xf8u);
    volatile float rounded = static_cast<float>(sum);
    At<float>(self, 0xf8u) = rounded;

    if (sum < 1.0f) { return; }

    void* const held = At<void*>(self, 0x104u);
    if (held != nullptr && static_cast<::nfs::car::SmackablePhysicsObject*>(self)->field_111 == 0) {
        Slot<DisposeFn>(held, 0x60u)(held);
        At<void*>(self, 0x104u) = nullptr;
    }

    void* const source = static_cast<unsigned char*>(self) + 0x2cu;
    Slot<RestartFn>(source, 0x08u)(source);
}

// 0x0066A200, thiscall, no stack arguments, bare `ret`.
//
// Rebuilds the float at +0xE4 out of three measurements:
//
//     +0xE4 = (count [+ count] + span) / extent
//
// where `count` is the whole word of the attribute 0xD1D3909A of the handle at
// +0xD0 taken through `fild`, `span` is what 0x006ED550 answers for the word
// the object at +0x2C identifies through its +0x60 slot, and `extent` is what
// the object +0x54 picks answers through its own +0x14 slot.  The doubling
// happens when the sub-object at +0xB4 answers zero through its +0x04 slot --
// `jne` at 0x0066A28B skips the `fadd st(0),st`, so a non-zero answer is the
// one that does not double.
//
// Before any of that, +0xE4 is set to minus one when the object at +0x114 is
// absent or the byte at +0x111 is set.  The value does not survive -- the tail
// writes the field again on every path -- but the three calls in between can
// read it, so the order is kept.  That write is a whole word (0xBF800000) and
// the tail's is a float, which is two types at one address; both go through
// StoreWord so that neither can be moved past the other.
//
// Each of the three measurements is rounded where the original's `fstp` rounds
// it and read back from the slot, and the quotient is built at the register
// stack's width before its own rounding.
void NFS_THISCALL PublishRatio_66a200(void* self) {
    if (At<void*>(self, 0x114u) == nullptr ||
        static_cast<::nfs::car::SmackablePhysicsObject*>(self)->field_111 != 0) {
        StoreWord(self, 0xe4u, 0xbf800000u);
    }

    void* const source = static_cast<unsigned char*>(self) + 0x2cu;

    volatile float span_slot = static_cast<float>(
        ::nfs::CodeAt<LookUpFn>(0x006ed550u)(
            Slot<IdentifyFn>(source, 0x60u)(source)));
    const float span = span_slot;

    void* const picked = Slot<PickFn>(source, 0x54u)(source);
    volatile float extent_slot =
        static_cast<float>(Slot<MeasureFn>(picked, 0x14u)(picked));
    const float extent = extent_slot;

    const void* count = GetValuePtr(
        static_cast<unsigned char*>(self) + 0xd0u, 0xd1d3909au, 0);
    if (count == nullptr) { count = DefaultValuePtr(4); }

    volatile float count_slot =
        static_cast<float>(*static_cast<const int*>(count));
    const float counted = count_slot;

    void* const asked = static_cast<unsigned char*>(self) + 0xb4u;
    const bool doubled = Slot<AskFn>(asked, 0x04u)(asked) == 0;

    long double ratio = counted;
    if (doubled) { ratio = ratio + ratio; }
    ratio = ratio + span;
    ratio = ratio / extent;

    volatile float published = static_cast<float>(ratio);
    const float landed = published;
    StoreWord(self, 0xe4u, landed);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066a170, nfs::attrib::AccumulateUntilOne_66a170);
NFS_DIAGNOSTIC_CODE(0x0066a170, nfs::attrib::AccumulateUntilOne_66a170);
NFS_BIND_CODE(0x0066a200, nfs::attrib::PublishRatio_66a200);
NFS_DIAGNOSTIC_CODE(0x0066a200, nfs::attrib::PublishRatio_66a200);
