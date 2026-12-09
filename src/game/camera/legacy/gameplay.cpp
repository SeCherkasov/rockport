#include "game/net/sessions/online_manager_storage.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/sim/dispatcher.h"
#include "game/world/collision/world_connection_reference.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/legacy/cdactiondrive.h"
#include "game/string/string.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);;
using InvertRigidTransform_6bde60Fn = void*(void* result, const void* source);;
}  // namespace nfs::camera
namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim {
}  // namespace nfs::sim





// Leaves out of the 0x004699D0..0x0046BB00 block: the small bodies of the
// gameplay-camera and event objects that live there.
//
// They have no subsystem in common beyond the address range -- what holds
// them together is that each does its own work and then makes at most two
// plain calls out of it. Half of them are one shape repeated: a constructor
// that copies its arguments into fixed fields, a predicate that answers yes
// for five values of one word, an accessor that picks one of two members.
// Those are written once with the numbers as parameters and instantiated per
// address, the way tiny9.cpp does it.
//
// Three readings in here were worth the time and are pointed at where they
// happen: 0x0046B720 takes both its arguments in registers MSVC chose itself
// and is regparm here; 0x0046B750 never reads either of its two arguments and
// throws both call results away, which is transcribed as it stands; and the
// two calls that go through the five-byte relays at 0x0045ED10 and 0x0045ED20
// are aimed one hop early, at 0x006BD920 and 0x006BD940, because our own jump
// now stands at the relays and their signature there is thiscall with no
// stack arguments, which is not what these call sites use.

// ------------------------------------------------------------- ours ----
// Declarations copied word for word from the definitions, so that a signature
// drifting apart is a build error rather than a wrong call.

namespace nfs::math {
}  // namespace nfs::math

namespace nfs::message {
}  // namespace nfs::message

namespace nfs::world {
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
}  // namespace nfs::world

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The same x87 `fabs` the math files use: one instruction on the stack top,
// not a library call, and it quiets nothing the compare would have seen.
float Abs(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

// ------------------------------------------- the original's side ----

// 0x006F8150, cdecl with two arguments; the caller adds 8 back.

// 0x007869C0, thiscall with one argument, `ret 0x4`.
using SwapFn = void NFS_THISCALL(void*, void*);

// 0x006BD920 and 0x006BD940, the far ends of the relays at 0x0045ED10 and
// 0x0045ED20. Both are cdecl with three arguments -- they shuffle the three
// into the order the stdcall entry behind them wants and let it clean up.
// The three are forwarded here in exactly the order the original pushed
// them; what each one means is the far end's business, not this file's.
using ThreeFn = void* (void*, const void*, const void*);

void CallThree_6bd940(void* first, const void* second, const void* third) {
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(first, second, third);
}

// ------------------------------------------------------ the shapes ----

// The predicate five of the bodies below share: yes for 2, 3, 4, 6 and 5,
// tested in that order, no for anything else. The original compares a full
// dword each time and the comparisons are equality, so signedness does not
// enter into it.
bool IsOneOfFive(int value) {
    return value == 2 || value == 3 || value == 4 || value == 6 || value == 5;
}

// The same five with one more state spliced into the middle of the chain:
// state 1 answers yes only when the byte handed alongside it is clear. Only
// the low byte of that word is looked at -- the original loads it with
// `mov al,BYTE PTR ...` over an eax that already held the state.
bool IsOneOfFiveOrCleared(int value, unsigned flag) {
    if (value == 2 || value == 3 || value == 4) {
        return true;
    }
    if (value == 1) {
        return (flag & 0xffu) == 0u;
    }
    return value == 6 || value == 5;
}

// Two accessors of one shape: a member that lives at a fixed offset inside
// whatever the first pointer field holds, and a fallback into the object at
// +0x1C when that field is null. The offsets differ, nothing else does.
template <unsigned Primary>
void* NFS_THISCALL SlotOf(void* self) {
    void* const held = At<void*>(self, Primary);
    if (held != nullptr) {
        return Bytes(held, 0x20);
    }
    return Bytes(At<void*>(self, 0x1c), 0x60);
}

}  // namespace

// 0x004699D0. The element at an index the array has, and null for one it does
// not. The bound is built the long way round in the original -- the index is
// first floored at zero (`setle`/`dec`/`and` against itself), then capped at
// count-1, and the answer is null unless the capped value is still the index
// that came in. Both the floor and the cap are signed, and the count is a
// signed word. Records are 24 bytes and the first of them is at +0x20.
void* NFS_THISCALL ElementAt_4699d0(void* self, int index) {
    const int last = At<short>(self, 0xc) - 1;
    const int floored = index > 0 ? index : 0;
    const int bounded = last < floored ? last : floored;
    if (index != bounded) {
        return nullptr;
    }
    return Bytes(self, 0x20u + static_cast<unsigned>(index) * 0x18u);
}

// 0x00469A10. How many bytes the array occupies with the count it carries:
// the header of 0x20 plus 24 per record. Written as two `lea`s in the
// original, one multiplying by three and one by eight.
unsigned NFS_THISCALL Extent_469a10(void* self) {
    return static_cast<unsigned>(At<short>(self, 0xc)) * 0x18u + 0x20u;
}

// 0x00469A60. Whether the signed counter at +0x28 has run out. The answer is
// a full dword: eax is cleared before `setle` fills its low byte.
unsigned NFS_THISCALL NotPositive_469a60(void* self) {
    return At<int>(self, 0x28) <= 0 ? 1u : 0u;
}

// 0x00469A90. Whether the hash held at +0x60 is anything other than the hash
// of the empty string at 0x00890978. The string is passed by its address in
// the image rather than as a literal of our own: a copy of the same bytes
// would hash the same but would not be the same pointer.
unsigned char NFS_THISCALL HashDiffers_469a90(void* self) {
    const unsigned empty = ::nfs::str::Hash(Text(NFS_AT_INT(sharedZeroSentinel)));
    return At<unsigned>(self, 0x60) != empty ? 1u : 0u;
}

// 0x00469AF0. The byte at +0x78 widened to a float. The original zero-extends
// it into a stack slot and reads that slot back with `fild`, so the value is
// 0..255 and never negative.
float NFS_THISCALL ByteAsFloat_469af0(void* self) {
    return static_cast<float>(At<unsigned char>(self, 0x78));
}

// 0x00469E30. Three flag bits of the word at +0x12C of the session object,
// and, when the third of them is set, one more question put to the object
// behind 0x009B0FA4 -- that one is ours since leaves16.cpp and is called by
// name. The answer is the byte at +0x47 of the member at +0x10; only al
// carries it, which is why the failing paths clear al rather than eax.
unsigned char Allows_469e30() {
    void* holder = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned flags = At<unsigned>(holder, 0x12c);
    if ((flags & 4u) != 0u && At<unsigned char>(holder, 0x0) == 2u) {
        return 0u;
    }
    if (((flags >> 6) & 1u) != 0u) {
        return 0u;
    }
    if (((flags >> 3) & 1u) != 0u) {
        if (::nfs::world::StateAllows_734fe0(NFS_OBJ(onlineManagerStorage, .field_04)) == 0u) {
            return 0u;
        }
        holder = NFS_OBJ(bss_0091CF90, .field_00);
    }
    return At<unsigned char>(At<void*>(holder, 0x10), 0x47);
}

// 0x0046A0F0. A 0x2C-byte constructor: everything cleared, the second
// argument kept whole at +0x24, and the low word of the first at +0x2A. Only
// the word is read -- `mov dx,WORD PTR [esp+0x4]` over an edx that had just
// carried the second argument to its field.
void* NFS_THISCALL Construct_46a0f0(void* self, unsigned first,
                                    unsigned second) {
    At<unsigned>(self, 0x24) = second;
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned short>(self, 0x28) = 0;
    At<unsigned short>(self, 0x2a) = static_cast<unsigned short>(first);
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    return self;
}

// 0x0046A130. The pair at +0x08 copied back over the pair at +0x00 and the
// word at +0x28 cleared.
void NFS_THISCALL Restore_46a130(void* self) {
    const unsigned first = At<unsigned>(self, 0x08);
    const unsigned second = At<unsigned>(self, 0x0c);
    At<unsigned>(self, 0x00) = first;
    At<unsigned>(self, 0x04) = second;
    At<unsigned short>(self, 0x28) = 0;
}

// 0x0046A6D0, vtable_00895120[14]. Eight fields cleared and two skipped:
// +0x54 and +0x64 are left exactly as they were. The floats are cleared as
// words by the canonical Reset method, without floating-point conversion.
void NFS_THISCALL CDActionDrive_Reset(void* self) { static_cast<CDActionDrive*>(self)->Reset(); }

// 0x0046A6F0. The teardown: hand the block at +0x20 and the handle at +0x4C
// to 0x006F8150, drop the reference at +0x34 when +0x38 says there is one,
// clear the back-pointer's +0x94, and null the handle.
//
// The null test on `this` is the original's and is kept, even though the very
// next instruction reads +0x4C off the same pointer regardless: it decides
// what the first call is handed, not whether the body runs.
void NFS_THISCALL Release_46a6f0(void* self) { CDActionDrive::ReleaseCar(static_cast<CDActionDrive*>(self)); }

// 0x0046AF00. The five-way question asked of an argument; full 1 or 0.
int IsOneOfFive_46af00(int value) { return IsOneOfFive(value) ? 1 : 0; }

// 0x0046AF30. The argument form also accepts state 1 with a clear flag.
int IsOneOfFiveOrCleared_46af30(int value, unsigned flag) {
    return IsOneOfFiveOrCleared(value, flag) ? 1 : 0;
}

// 0x0046B020. The float at +0xB4 against the zero at 0x00890968: at or below
// it both bytes go up, above it only the second does. The unordered case
// follows the greater-than one, as `test ah,0x41` / `jp` has it, and as `<=`
// does here.
void NFS_THISCALL RaiseFlags_46b020(void* self) {
    if (At<float>(self, 0xb4) <= Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned char>(self, 0xa2) = 1;
        At<unsigned char>(self, 0xa4) = 1;
        return;
    }
    At<unsigned char>(self, 0xa4) = 1;
}

// 0x0046B630 and 0x0046B730, vtable_00894cc8[35] and vtable_00894d60[17].
// One shape, two primary offsets.
void* NFS_THISCALL SlotOf_46b630(void* self) { return SlotOf<0xa0>(self); }
void* NFS_THISCALL SlotOf_46b730(void* self) { return SlotOf<0x254>(self); }

// 0x0046B720. The two-dimensional cross product of two pairs, and the one
// body in this file whose arguments arrive outside any standard convention:
// the left pair in eax and the right in ecx, neither of which the body ever
// writes. regparm(3) hands out eax, edx and ecx in that order, so the middle
// one is a placeholder nothing fills in and nothing reads. The subtraction is
// kept in the original's order -- `fsubp st(1),st` takes the second product
// from the first, not the other way round.
float NFS_REGPARM3 Cross2_46b720(const float* left, unsigned /*unused_edx*/,
                                 const float* right) {
    return left[1] * right[0] - right[1] * left[0];
}

// 0x0046B750. Transcribed as it stands, which is odd enough to say out loud:
// neither of its two arguments is ever read, the block it builds the matrix
// from is uninitialised stack, and the inverse it then takes is thrown away
// with the frame. Nothing in the image calls it. It is stdcall, not thiscall
// -- ecx is never touched -- and `ret 0x8` is the whole of what its two
// arguments do.
//
// The frame is 0x90 bytes aligned to sixteen because that is what the
// original reserves and aligns, and both callees read and write inside it at
// the offsets below.
void NFS_STDCALL InvertScratch_46b750(unsigned /*unused*/, unsigned /*unused*/) {
    alignas(16) unsigned char frame[0x90];
    ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60)(frame + 0x10, frame + 0x50);
    CallThree_6bd940(frame + 0x00, frame + 0x10, nullptr);
}

// 0x0046B7A0. Five dwords from +0x00 and the triple at +0x20 copied out of
// the argument into this. The original moves the last two of them through the
// coprocessor and the rest as integers; that split is kept, because a float
// round trip is not an integer copy for a signalling NaN.
void* NFS_THISCALL Copy_46b7a0(void* self, const void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(self, 0x0c) = At<unsigned>(source, 0x0c);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x20) = At<unsigned>(source, 0x20);
    At<float>(self, 0x24) = At<float>(source, 0x24);
    At<float>(self, 0x28) = At<float>(source, 0x28);
    return self;
}

// 0x0046B920. Four arguments spread over seven fields: a triple from the
// first pointer into +0x90, two loose dwords into +0x9C and +0xA0, and a
// triple from the last pointer into +0xB0. The original loads the last two
// floats of that triple before it stores either, which reverses nothing --
// `fld +0x08` then `fld +0x04` puts +0x04 on top, and it is stored first.
void NFS_THISCALL Store_46b920(void* self, const void* first, unsigned second,
                               unsigned third, const void* fourth) {
    At<unsigned>(self, 0x90) = At<unsigned>(first, 0x0);
    At<unsigned>(self, 0x94) = At<unsigned>(first, 0x4);
    At<unsigned>(self, 0x98) = At<unsigned>(first, 0x8);
    At<unsigned>(self, 0xa0) = third;
    At<unsigned>(self, 0x9c) = second;
    At<float>(self, 0xb4) = At<float>(fourth, 0x4);
    At<unsigned>(self, 0xb0) = At<unsigned>(fourth, 0x0);
    At<float>(self, 0xb8) = At<float>(fourth, 0x8);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x004699d0, nfs::camera::ElementAt_4699d0);
NFS_DIAGNOSTIC_CODE(0x004699d0, nfs::camera::ElementAt_4699d0);
NFS_BIND_CODE(0x00469a10, nfs::camera::Extent_469a10);
NFS_DIAGNOSTIC_CODE(0x00469a10, nfs::camera::Extent_469a10);
NFS_BIND_CODE(0x00469a60, nfs::camera::NotPositive_469a60);
NFS_DIAGNOSTIC_CODE(0x00469a60, nfs::camera::NotPositive_469a60);
NFS_BIND_CODE(0x00469a90, nfs::camera::HashDiffers_469a90);
NFS_DIAGNOSTIC_CODE(0x00469a90, nfs::camera::HashDiffers_469a90);
NFS_BIND_CODE(0x00469af0, nfs::camera::ByteAsFloat_469af0);
NFS_DIAGNOSTIC_CODE(0x00469af0, nfs::camera::ByteAsFloat_469af0);
NFS_BIND_CODE(0x00469e30, nfs::camera::Allows_469e30);
NFS_DIAGNOSTIC_CODE(0x00469e30, nfs::camera::Allows_469e30);
NFS_BIND_CODE(0x0046a0f0, nfs::camera::Construct_46a0f0);
NFS_DIAGNOSTIC_CODE(0x0046a0f0, nfs::camera::Construct_46a0f0);
NFS_BIND_CODE(0x0046a130, nfs::camera::Restore_46a130);
NFS_DIAGNOSTIC_CODE(0x0046a130, nfs::camera::Restore_46a130);
NFS_BIND_CODE(0x0046a6d0, nfs::camera::CDActionDrive_Reset);
NFS_DIAGNOSTIC_CODE(0x0046a6d0, nfs::camera::CDActionDrive_Reset);
NFS_BIND_CODE(0x0046a6f0, nfs::camera::Release_46a6f0);
NFS_DIAGNOSTIC_CODE(0x0046a6f0, nfs::camera::Release_46a6f0);
NFS_BIND_CODE(0x0046af00, nfs::camera::IsOneOfFive_46af00);
NFS_DIAGNOSTIC_CODE(0x0046af00, nfs::camera::IsOneOfFive_46af00);
NFS_BIND_CODE(0x0046af30, nfs::camera::IsOneOfFiveOrCleared_46af30);
NFS_DIAGNOSTIC_CODE(0x0046af30, nfs::camera::IsOneOfFiveOrCleared_46af30);
NFS_BIND_CODE(0x0046b020, nfs::camera::RaiseFlags_46b020);
NFS_DIAGNOSTIC_CODE(0x0046b020, nfs::camera::RaiseFlags_46b020);
NFS_BIND_CODE(0x0046b630, nfs::camera::SlotOf_46b630);
NFS_DIAGNOSTIC_CODE(0x0046b630, nfs::camera::SlotOf_46b630);
NFS_BIND_CODE(0x0046b720, nfs::camera::Cross2_46b720);
NFS_DIAGNOSTIC_CODE(0x0046b720, nfs::camera::Cross2_46b720);
NFS_BIND_CODE(0x0046b730, nfs::camera::SlotOf_46b730);
NFS_DIAGNOSTIC_CODE(0x0046b730, nfs::camera::SlotOf_46b730);
NFS_BIND_CODE(0x0046b750, nfs::camera::InvertScratch_46b750);
NFS_DIAGNOSTIC_CODE(0x0046b750, nfs::camera::InvertScratch_46b750);
NFS_BIND_CODE(0x0046b7a0, nfs::camera::Copy_46b7a0);
NFS_DIAGNOSTIC_CODE(0x0046b7a0, nfs::camera::Copy_46b7a0);
NFS_BIND_CODE(0x0046b920, nfs::camera::Store_46b920);
NFS_DIAGNOSTIC_CODE(0x0046b920, nfs::camera::Store_46b920);

// Original 0x0046A660 used an SEH frame around three handle releases.
//
// 0x0046B590 is replaced in world/groundsnap.cpp. It reads esi and edi
// without ever writing them: MSVC 7.1 handed two of its arguments out in
// those registers, and no GCC convention puts an argument in esi or edi, so
// the replacement takes them through an NFS_TAKE_ESI_EDI thunk. The body
// clamps the float at +0x04 of the object esi points at and adds a table
// entry indexed by edi.
