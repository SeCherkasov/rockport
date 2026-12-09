#include "game/car/physics/object_collision.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/world_contact_solver.h"
#include "game/attrib/instances/attrib.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}  // namespace nfs::attrib
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory



// 0x00697CE0, 1289 bytes, 313 instructions, thiscall, `ret 0x8` -- `this` in
// ecx (`mov edi,ecx` at 0x00697CFF) and two stack words. One caller:
// 0x006BA510.
//
// The frame. Entry esp is E; `push -1`, `push 0x87C1F0`, `push fs:0`,
// `sub esp,0x1E4` and four register pushes put esp at S = E-0x200, and the
// epilogue agrees: `mov ecx,[esp+0x1f4]` reads S+0x1F4 = E-0xC, the saved
// fs:0. So the two arguments are S+0x204 = E+4 (the array of records) and
// S+0x208 = E+8 (how many of them), and the second is signed -- `jle` at
// 0x00697DCF and `jl` at 0x00697F84.
//
//   S+0x10   the record index; overwritten on the hit path by the length of
//            the hit normal (`fstp [esp+0x14]` at 0x00697FD4 with esp = S-4),
//            which is safe because that path never goes back round
//   S+0x14   a scratch for the two lengths the square root is asked about
//   S+0x18   a 0x20-byte probe block, cleared once at 0x00697DAB..0x00697DCB
//            and refilled every turn: a point at +0x00, the record's own
//            triple at +0x0C, and two scaled radii at +0x18 and +0x1C. It is
//            what 0x00488830 is handed, and the last two words are the only
//            reason the attribute arithmetic at the head exists -- nothing in
//            this body reads them back.
//   S+0x38   the smaller of the first two elements of the attribute array
//   S+0x3C   the first element of that array, moved as a word
//   S+0x40   one narrowed product, read twice (`fld`/`fmul [esp+0x40]`)
//   S+0x48   the third narrowed product
//   S+0x4C   a CollectionHandle, 0x14 bytes
//   S+0x60   0x80 bytes of message slots -- ResetSlots_68a2d0 builds them and
//            0x006211D0 takes the same 0x80 bytes by value at the end
//   S+0xE0   the query object, 0x114 bytes. 0x00487160 builds it and writes
//            as far as the byte at +0x110, and S+0xE0+0x114 = S+0x1F4, the
//            saved fs:0 -- the two readings agree.
//
// The head reads the attribute array at `this->[0x84] + 0xE0` three times,
// each time through Attrib_ArrayGetCount, and each time falls back on
// Attrib_DefaultValuePtr(4) when the array is too short: element 0 needs a
// count above nought, element 1 a count above one. The two elements are then
// compared, and the comparison is `test ah,0x5` with `jp` at 0x00697D94 --
// the parity branch takes "greater", "equal" and "unordered" together, so
// what is kept is the plain `second < first ? second : first`, false on a
// NaN exactly as C++ has it. The `fst [esp+0x10]` at 0x00697D89 narrows the
// second value before the comparison keeps the wide one; both come straight
// out of four bytes of memory, so the narrowing changes nothing and is not
// reproduced with a slot.
//
// The walk. For every record of 0x30 bytes: build the query object out of
// `this+0x60`, bind a handle to the record's +0x2C, put the record's position
// plus the target's +0x10 triple into the probe, scale the two attribute
// values by the bound collection's +0xE0, carry the record's own triple
// through the target's three basis rows at +0x70, +0x80 and +0x90, scale
// those three by the owner's +0x40, +0x44 and +0x48, and put the length of
// what comes out into the query at +0x10C. Then 0x00488830 is asked. A no
// releases the handle and moves to the next record; a yes does the work below
// and returns -- the loop has one exit and it is the first hit.
//
// The hit. ResetSlots_68a2d0 lays out the message, the length of the query's
// +0xF0 triple is taken, the slots are filled from the query's result fields
// (+0xD8..+0xEC at +0x20..+0x28 and +0x70..+0x78) and from the second slot of
// the vtable at `this+0x48`, the flag word at +0x1C gets bits 0 and 1 set,
// bit 2 cleared and bit 7 taken from `query->[0x108] == 2`, and the slot at
// +0x5C takes the length divided by the query's +0xD0. That division is
// guarded by `test ah,0x41` with `jne` at 0x006980E0 over an `fcomp` against
// the nought at 0x00890968: the mask takes C3 and C0 together, so "equal",
// "less" and "unordered" all go to the nought arm and only a strictly
// positive, ordered value is divided into. Finally a 0x88-byte message is
// taken from the bump arena, the 0x80 bytes of slots go into it by value, and
// the query's +0x98 and +0xA4 triples are written back to the target at +0x20
// and +0x50.
//
// The `add eax,0x8` at 0x00698023 is dead -- eax is overwritten at 0x00698032
// before any read -- and is left out rather than transcribed. The MSVC
// exception frame and the state word at S+0x1FC are not reproduced; the
// module is built -fno-exceptions and the handle is released by hand on both
// paths, which is what the original does when nothing throws.
//
// Rounding: every `fst`/`fstp` of the original into a slot this body reads
// back goes through a volatile float. They are at 0x00697E60, 0x00697E6A,
// 0x00697ED6 (read twice), 0x00697ECD, 0x00697EF8, 0x00697FC6 and 0x00697FD4.


namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3 when the expression is made of floats, and neither
// is a cast from a wider one; the volatile slot is the only thing that always
// narrows.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The 0x80 bytes 0x006211D0 takes by value. The payload type in
// `message/messageconstruct.cpp` is file-local, so the address is reached with
// a local type of the same width.
struct Payload {
    unsigned word[32];
};
static_assert(sizeof(Payload) == 0x80, "the payload is 0x80 bytes");

// 0x00487160 -- thiscall, one stack word, `ret 0x4`; not ours. It builds the
// query object out of the vtable of the thing it is handed, and it is the
// body that says the object is 0x114 bytes: it writes a byte at +0x110.

// The real vtable of the sub-object at `this+0x48`.
using AskSlotFn = void* NFS_THISCALL(void* self);

// 0x005C5E80 -- cdecl, one word, `fld [esp+4]; fsqrt; ret`; ours
// (nfs::math::SquareRootRaw). The answer stays in st(0) at its full width.
using SqrtFn = long double(float square);

// 0x00627400 -- cdecl, one word, bare `ret`; ours (nfs::memory::BumpAllocate).
using AllocateFn = void*(unsigned bytes);

// 0x006211D0 -- thiscall, `ret 0x80`; ours (nfs::message::Construct_6211d0).
using BuildMessageFn = void* NFS_THISCALL(void* self, Payload payload);

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

void NFS_THISCALL SweepProbesForHit_697ce0(void* self, void* records,
                                           int count) {
    // Element 0 of the attribute array at `this->[0x84] + 0xE0`, taken as a
    // word the way the original takes it.
    void* owner = At<void*>(self, 0x84);
    void* firstSlot = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(&At<Array>(
        owner, 0xe0)) != 0u
                          ? static_cast<void*>(Bytes(owner, 0xe8))
                          : DefaultValuePtr(4);
    const float firstValue = At<float>(firstSlot, 0);

    owner = At<void*>(self, 0x84);
    void* const lowSlot = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(&At<Array>(
        owner, 0xe0)) != 0u
                              ? static_cast<void*>(Bytes(owner, 0xe8))
                              : DefaultValuePtr(4);

    owner = At<void*>(self, 0x84);
    void* const highSlot = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(&At<Array>(
        owner, 0xe0)) > 1u
                               ? static_cast<void*>(Bytes(owner, 0xec))
                               : DefaultValuePtr(4);

    const float low = At<float>(lowSlot, 0);
    const float high = At<float>(highSlot, 0);
    const float chosen = (high < low) ? high : low;

    void* const target = *At<void**>(self, 0x78);

    // S+0x18: cleared once, before the count is looked at.
    float probe[8];
    for (unsigned word = 0; word < 8u; ++word) {
        probe[word] = 0.0f;
    }

    if (count <= 0) {
        return;
    }

    unsigned char* const table = static_cast<unsigned char*>(records);
    for (int index = 0; index < count; ++index) {
        unsigned char* const record = table + static_cast<unsigned>(index) * 0x30u;

        unsigned char query[0x114];
        ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(query)).FromSource(Bytes(self, 0x60));

        CollectionHandle handle;
        CollectionHandle::BindSurfaceOrFallback(&handle, At<Collection*>(record, 0x2c));

        probe[0] = Narrow(Wide(At<float>(record, 0x00)) +
                          At<float>(target, 0x10));
        probe[1] = Narrow(Wide(At<float>(record, 0x04)) +
                          At<float>(target, 0x14));
        probe[2] = Narrow(Wide(At<float>(record, 0x08)) +
                          At<float>(target, 0x18));

        // The record's own triple is moved word for word, and read back as
        // floats only out of the record itself.
        ::nfs::StoreWord(probe, 0x0c, At<unsigned>(record, 0x10));
        ::nfs::StoreWord(probe, 0x10, At<unsigned>(record, 0x14));
        ::nfs::StoreWord(probe, 0x14, At<unsigned>(record, 0x18));

        // Both radii are scaled by one wide reading of the bound
        // collection's +0xE0.
        const long double reach =
            At<float>(reinterpret_cast<void*>(handle.base), 0xe0);
        probe[6] = Narrow(Wide(chosen) * reach);
        probe[7] = Narrow(Wide(firstValue) * reach);

        const long double alongX =
            (Wide(At<float>(record, 0x14)) * At<float>(target, 0x74) +
             Wide(At<float>(record, 0x18)) * At<float>(target, 0x78)) +
            Wide(At<float>(record, 0x10)) * At<float>(target, 0x70);
        const long double alongY =
            (Wide(At<float>(record, 0x18)) * At<float>(target, 0x88) +
             Wide(At<float>(record, 0x14)) * At<float>(target, 0x84)) +
            Wide(At<float>(record, 0x10)) * At<float>(target, 0x80);
        const long double alongZ =
            (Wide(At<float>(record, 0x14)) * At<float>(target, 0x94) +
             Wide(At<float>(record, 0x18)) * At<float>(target, 0x98)) +
            Wide(At<float>(record, 0x10)) * At<float>(target, 0x90);

        owner = At<void*>(self, 0x84);
        const float scaledZ = Narrow(alongZ);                       // S+0x48
        const float scaledX = Narrow(alongX * At<float>(owner, 0x40));
        const long double scaledY = alongY * At<float>(owner, 0x44);
        const long double outZ = Wide(scaledZ) * At<float>(owner, 0x48);

        const float reachSquared =
            Narrow((outZ * outZ + scaledY * scaledY) +
                   Wide(scaledX) * scaledX);
        At<float>(query, 0x10c) = static_cast<float>(
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(reachSquared));

        owner = At<void*>(self, 0x84);
        At<unsigned>(query, 0xbc) = At<unsigned>(owner, 0x80);
        At<unsigned>(query, 0xc0) = At<unsigned>(owner, 0x84);
        At<unsigned>(query, 0xc4) = At<unsigned>(owner, 0x88);

        if (::nfs::car::WorldContactSolver(
                *reinterpret_cast<::nfs::car::CollisionFrame*>(query)).Resolve(
                *reinterpret_cast<::nfs::car::WorldContact*>(probe), 16)
            == 0u) {
            HandleRelease(&handle);
            continue;
        }

        unsigned char slots[0x80];
        ::nfs::car::ObjectCollisionInfo::Initialize(slots);

        const float normalSquared =
            Narrow((Wide(At<float>(query, 0xf0)) * At<float>(query, 0xf0) +
                    Wide(At<float>(query, 0xf4)) * At<float>(query, 0xf4)) +
                   Wide(At<float>(query, 0xf8)) * At<float>(query, 0xf8));
        const float normalLength =
            Narrow(::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(normalSquared));

        ::nfs::StoreWord(slots, 0x00, probe[0]);
        ::nfs::StoreWord(slots, 0x04, probe[1]);
        ::nfs::StoreWord(slots, 0x08, probe[2]);
        ::nfs::StoreWord(slots, 0x10, probe[3]);
        ::nfs::StoreWord(slots, 0x14, probe[4]);
        ::nfs::StoreWord(slots, 0x18, probe[5]);

        void* const seat = Bytes(self, 0x48);
        void** const vtable = *reinterpret_cast<void***>(seat);
        void* const answered = reinterpret_cast<AskSlotFn*>(vtable[1])(seat);

        At<unsigned>(slots, 0x3c) = At<unsigned>(answered, 0x08);
        At<unsigned>(slots, 0x50) = At<unsigned>(target, 0x20);
        At<unsigned>(slots, 0x54) = At<unsigned>(target, 0x24);
        At<unsigned>(slots, 0x58) = At<unsigned>(target, 0x28);
        At<unsigned>(slots, 0x0c) = At<unsigned>(record, 0x0c);

        unsigned flags = (At<unsigned>(slots, 0x1c) & ~4u) | 3u;
        const unsigned tag = (At<unsigned>(query, 0x108) == 2u) ? 0x80u : 0u;
        flags ^= (flags ^ tag) & 0x80u;
        At<unsigned>(slots, 0x1c) = flags;

        At<unsigned>(slots, 0x7c) = reinterpret_cast<unsigned>(handle.collection);
        At<unsigned>(slots, 0x74) = At<unsigned>(query, 0xe8);
        At<unsigned>(slots, 0x24) = At<unsigned>(query, 0xdc);
        At<unsigned>(slots, 0x70) = At<unsigned>(query, 0xe4);
        At<unsigned>(slots, 0x20) = At<unsigned>(query, 0xd8);
        ::nfs::StoreWord(slots, 0x2c, normalLength);
        At<unsigned>(slots, 0x78) = At<unsigned>(query, 0xec);
        At<unsigned>(slots, 0x28) = At<unsigned>(query, 0xe0);

        const long double share =
            (At<float>(query, 0xd0) > 0.0f)
                ? Wide(*reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface))) /
                      At<float>(query, 0xd0)
                : Wide(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)));
        At<float>(slots, 0x5c) = static_cast<float>(share * normalLength);

        At<unsigned>(slots, 0x30) = At<unsigned>(record, 0x20);
        At<unsigned>(slots, 0x34) = At<unsigned>(record, 0x24);
        At<unsigned>(slots, 0x38) = At<unsigned>(record, 0x28);
        At<unsigned>(slots, 0x6c) = 0u;

        void* const message = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(0x88u);
        if (message != nullptr) {
            Payload payload;
            ::nfs::CopyWords(payload.word, slots, 0x20u);
            ::nfs::CodeAt<BuildMessageFn>(0x006211d0u)(message, payload);
        }

        At<unsigned>(target, 0x30) = At<unsigned>(query, 0xa4);
        At<unsigned>(target, 0x34) = At<unsigned>(query, 0xa8);
        At<unsigned>(target, 0x38) = At<unsigned>(query, 0xac);
        At<unsigned>(target, 0x20) = At<unsigned>(query, 0x98);
        At<unsigned>(target, 0x24) = At<unsigned>(query, 0x9c);
        At<unsigned>(target, 0x28) = At<unsigned>(query, 0xa0);

        HandleRelease(&handle);
        return;
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00697ce0, nfs::attrib::SweepProbesForHit_697ce0);
NFS_DIAGNOSTIC_CODE(0x00697ce0, nfs::attrib::SweepProbesForHit_697ce0);
