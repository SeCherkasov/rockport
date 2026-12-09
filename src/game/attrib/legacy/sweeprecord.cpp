#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
// 0x00698EA0 -- run the sweep at 0x00488F70 and, when it answers yes, fill the
// caller's record out of what it left behind.
//
// Convention: `this` in ecx (`mov ebp,ecx`) and `ret 0x1C` at both exits --
// thiscall over seven stack words. The answer is `al`: one when the sweep hit,
// zero when it did not, and the record is untouched in the second case.
//
// The frame is 0x280 bytes and it divides in three: 0x58 bytes of scalars and
// vectors from +0x10, then two 0x114-byte blocks, one at +0x68 and one at
// +0x17C. The two blocks are the same shape -- 0x00487160 fills the first and
// 0x00487000 the second, and both of them write up to +0xFC -- and the pair of
// words this body sets in each, the byte at +0xC8 and the word at +0xCC, are
// exactly the two the sweep reads back out of them.
//
// The eight words at +0x24 are one thing and not two: they are zeroed together
// at 0x00698FB4, their address is what both the placing call and the sweep are
// handed, and the sweep reads the first six of them as a pair of vectors. The
// last two are written here and read by the placing call alone.
//
// Three pushes stand in the middle of the frame rather than at its foot, and
// each of them shifts every `[esp+N]` under it by four bytes: the block at
// 0x006991A1, the sqrt argument at 0x00699229 which is only taken back at
// 0x0069927D, and the sqrt argument at 0x00699177. The seventh argument is
// read at +0x2AC where esp is level and at +0x2A8 where it is not; every
// offset below is taken from the point it is written at.
//
// The half-extents at the head are the same expression three times over, each
// on a different pair of the three doubled sides: MSVC rounds two of the three
// sums to a float on the way and keeps the third on the register stack, so the
// rounding is one-sided and written out slot by slot rather than declared.
//
// The value the record's distance is scaled by uses the mask 0x41 with `jne`,
// which leaves exactly "greater" on the straight path: the reciprocal is taken
// only when the sweep's own scalar is above zero, and an unordered compare goes
// with the zero.
//
// Three stores of the original are dead and are not written here: the word at
// +0x14, the copy of the second vector into +0x18..+0x20 whose only reader is
// the copy into +0x24 that follows it, and the `add eax,0x8` at 0x0069928F,
// where eax is reloaded two instructions later.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "platform/win32/collidewatch.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::sweep21 {
}  // namespace nfs::sweep21



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const float* Floats(void* base, unsigned offset) {
    return reinterpret_cast<const float*>(
        static_cast<unsigned char*>(base) + offset);
}

void* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

// The name a value carries does not keep it wide.
inline long double Wide(float value) { return value; }

// A virtual call: the table comes out of the object and the object rides in
// ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0x0u), offset);
}

// The two blocks the sweep works between, and the size the frame gives them.
constexpr unsigned kBlockSize = 0x114u;

// The scale the three half-extents pass through, in the order the original
// applies them.
constexpr auto kHalf = NFS_DATA_LOCATION(rdata_008A939C);
constexpr auto kGrow = NFS_DATA_LOCATION(rdata_008AB384);
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);

// 1000000.0f, pushed as a word.
constexpr unsigned kFarBits = 0x49742400u;

// The sweep's own reach.
constexpr unsigned kReach = 0x20u;

// Where the two blocks keep the pair of words this body sets.
constexpr unsigned kEnabledAt = 0xc8u;
constexpr unsigned kMarkAt = 0xccu;

using RootFn = long double(float value);
using PlaceFn = void NFS_THISCALL(void* self, void* carried, float* query,
                                  void* block);
using OwnerFn = void* NFS_THISCALL(void* part);
using ReportFn = void NFS_THISCALL(void* part, void* rows, unsigned flags);

// 0x00698FE0, 0x00699009 and 0x00699039 -- the same question three times, and
// the original asks it three times rather than once.
const float* ElementOrDefault(void* holder, unsigned least, unsigned offset) {
    void* const array = At<void*>(holder, 0x84u);
    if (static_cast<const Array*>(Shift(array, 0xc0u))->Count() > least) {
        return Floats(array, offset);
    }
    return static_cast<const float*>(
        DefaultValuePtr(4u));
}

// One row of the frame at +0x70 against a three-word vector, in the order the
// original adds them.
long double Row(const float* vector, const float* row) {
    return Wide(vector[2]) * row[2] + Wide(vector[1]) * row[1] +
           Wide(vector[0]) * row[0];
}

}  // namespace

unsigned char NFS_THISCALL RigidBody_ResolveWorldOBBCollision(void* self, const float* one,
                                                 const float* two,
                                                 void* record, void* source,
                                                 const float* three,
                                                 void* fourth, void* fifth) {
    ::nfs::NoteCollidePath(::nfs::kPathWorldBox);
    void* const frame = At<void*>(At<void*>(self, 0x78u), 0x0u);

    unsigned char probe[kBlockSize];
    ::nfs::car::CollisionFrameBuilder(*reinterpret_cast<::nfs::car::CollisionFrame*>(probe))
        .FromSource(Shift(self, 0x60u));

    // 0x00698EC5. Three doubled sides, and three half-extents out of them.
    const long double first_side = Wide(At<float>(source, 0x98u));
    const long double second_side = Wide(At<float>(source, 0x94u));
    const long double third_side = Wide(At<float>(source, 0x90u));
    const long double side_a = first_side + first_side;
    const long double side_b = second_side + second_side;
    const long double side_c = third_side + third_side;

    float squared_c;
    {
        volatile float rounded = side_c * side_c;
        squared_c = rounded;
    }
    const long double squared_b = side_b * side_b;
    const long double squared_a = side_a * side_a;

    float axes[3] = {0.0f, 0.0f, 0.0f};
    float lower[3] = {0.0f, 0.0f, 0.0f};
    float extents[3];
    {
        volatile float sum = (squared_a + squared_b) * Constant(NFS_LOCATION_ADDRESS(kHalf));
        const float carried = sum;
        volatile float scaled = Wide(carried) * Constant(NFS_LOCATION_ADDRESS(kGrow));
        extents[0] = scaled;
    }
    {
        volatile float sum = (squared_a + Wide(squared_c)) * Constant(NFS_LOCATION_ADDRESS(kHalf));
        const float carried = sum;
        volatile float scaled = Wide(carried) * Constant(NFS_LOCATION_ADDRESS(kGrow));
        extents[1] = scaled;
    }
    {
        // The third sum is never put down: it stays on the register stack all
        // the way to the one store below.
        volatile float scaled =
            (squared_b + Wide(squared_c)) * Constant(NFS_LOCATION_ADDRESS(kHalf)) * Constant(NFS_LOCATION_ADDRESS(kGrow));
        extents[2] = scaled;
    }

    unsigned char shape[kBlockSize];
    ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(shape)).FromValues(
            Floats(source, 0x10u), __builtin_bit_cast(float, kFarBits),
            extents, axes, three, lower, static_cast<const float*>(source));

    // 0x00698FB2. Eight words, zeroed together and handed on as one.
    float query[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

    // 0x00698FD0. Two elements of one array, each with the four-byte default
    // behind it, and the question asked afresh every time.
    const float* const held = ElementOrDefault(self, 0u, 0xc8u);
    const float* const second = ElementOrDefault(self, 1u, 0xccu);
    const float* const first = ElementOrDefault(self, 0u, 0xc8u);

    // 0x00699058. Mask 0x5 with `jp`: the straight path is exactly "less", so
    // what comes out is the smaller of the two with ties going to the second.
    const float smaller = (*first < *second) ? *first : *second;

    query[0] = two[0];
    query[1] = two[1];
    query[2] = two[2];
    query[3] = one[0];
    query[4] = one[1];
    query[5] = one[2];

    // 0x006990CF. Both numbers go through the same scale.
    {
        const float factor = At<float>(At<void*>(fifth, 0x8u), 0xe8u);
        volatile float picked = Wide(smaller) * factor;
        query[6] = picked;
        volatile float other = Wide(*held) * factor;
        query[7] = other;
    }

    // 0x006990FC. Three rows of the frame against the first vector, scaled by
    // the three words at the head of the holder's own block.
    const float* const scale = Floats(At<void*>(self, 0x84u), 0x70u);
    const long double along = Row(&query[3], Floats(frame, 0x70u));
    const long double across = Row(&query[3], Floats(frame, 0x80u));
    const long double up = Row(&query[3], Floats(frame, 0x90u));

    float up_kept;
    {
        volatile float rounded = up;
        up_kept = rounded;
    }
    float along_scaled;
    {
        volatile float rounded = along * scale[0];
        along_scaled = rounded;
    }
    const long double across_scaled = across * scale[1];
    const long double up_scaled = Wide(up_kept) * scale[2];

    float spread;
    {
        volatile float rounded = up_scaled * up_scaled +
                                 across_scaled * across_scaled +
                                 Wide(along_scaled) * along_scaled;
        spread = rounded;
    }
    {
        volatile float rooted = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(spread);
        At<float>(probe, 0x10cu) = rooted;
    }

    // 0x0069919D. The holder places the sweep, then the sweep runs.
    Slot<PlaceFn>(self, 0x34u)(self, fifth, query, probe);

    At<unsigned char>(probe, kEnabledAt) = 0u;
    At<unsigned>(probe, kMarkAt) = 0u;
    At<unsigned char>(shape, kEnabledAt) = 1u;
    At<unsigned>(shape, kMarkAt) = 0u;

    if (!::nfs::car::PairContactSolver(
            *reinterpret_cast<::nfs::car::CollisionFrame*>(probe))
             .Resolve(*reinterpret_cast<::nfs::car::CollisionFrame*>(shape),
                      *reinterpret_cast<::nfs::car::WorldContact*>(query), kReach)) {
        return 0u;
    }

    // 0x006991F3. How far the sweep travelled.
    float travelled;
    {
        volatile float rounded =
            Wide(At<float>(probe, 0xf0u)) * At<float>(probe, 0xf0u) +
            Wide(At<float>(probe, 0xf4u)) * At<float>(probe, 0xf4u) +
            Wide(At<float>(probe, 0xf8u)) * At<float>(probe, 0xf8u);
        travelled = rounded;
    }
    float distance;
    {
        volatile float rooted = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(travelled);
        distance = rooted;
    }

    // 0x0069923A. The record takes shape.
    At<float>(record, 0x50u) = At<float>(frame, 0x20u);
    At<float>(record, 0x54u) = At<float>(frame, 0x24u);
    At<float>(record, 0x58u) = At<float>(frame, 0x28u);

    At<float>(record, 0x60u) = three[0];
    At<float>(record, 0x64u) = three[1];
    At<float>(record, 0x68u) = three[2];

    At<unsigned>(record, 0x0cu) = At<unsigned>(fourth, 0x4u);

    void* const part = Shift(self, 0x48u);
    void* const owner = Slot<OwnerFn>(part, 0x4u)(part);
    At<unsigned>(record, 0x3cu) = At<unsigned>(owner, 0x8u);

    const unsigned flags = (At<unsigned>(record, 0x1cu) & 0xfffffffau) | 0x2u;
    At<unsigned>(record, 0x1cu) = flags;

    At<unsigned>(record, 0x7cu) = At<unsigned>(fifth, 0x4u);

    At<float>(record, 0x10u) = one[0];
    At<float>(record, 0x14u) = one[1];
    At<float>(record, 0x18u) = one[2];

    At<float>(record, 0x00u) = two[0];
    At<float>(record, 0x04u) = two[1];
    At<float>(record, 0x08u) = two[2];

    // 0x006992D3. One bit of the flags word follows a word of the probe.
    const unsigned bit = (At<unsigned>(probe, 0x108u) == 2u) ? 0x80u : 0u;
    At<unsigned>(record, 0x1cu) = ((bit ^ flags) & 0x80u) ^ flags;

    At<float>(record, 0x70u) = At<float>(probe, 0xe4u);
    At<float>(record, 0x74u) = At<float>(probe, 0xe8u);
    At<float>(record, 0x78u) = At<float>(probe, 0xecu);

    At<float>(record, 0x20u) = At<float>(probe, 0xd8u);
    At<float>(record, 0x24u) = At<float>(probe, 0xdcu);
    At<float>(record, 0x28u) = At<float>(probe, 0xe0u);

    At<float>(record, 0x2cu) = distance;
    At<unsigned>(record, 0x6cu) = 0u;

    // 0x0069930F. Mask 0x41 with `jne` leaves exactly "greater" alone.
    const float scalar = At<float>(probe, 0xd0u);
    {
        volatile float rounded =
            (scalar > Constant(NFS_LOCATION_ADDRESS(kZero)) ? Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) / scalar
                                      : Wide(Constant(NFS_LOCATION_ADDRESS(kZero)))) *
            distance;
        At<float>(record, 0x5cu) = rounded;
    }

    {
        volatile float rounded = Wide(two[0]) - At<float>(frame, 0x10u);
        At<float>(record, 0x30u) = rounded;
    }
    {
        volatile float rounded = Wide(two[1]) - At<float>(frame, 0x14u);
        At<float>(record, 0x34u) = rounded;
    }
    {
        volatile float rounded = Wide(two[2]) - At<float>(frame, 0x18u);
        At<float>(record, 0x38u) = rounded;
    }

    Slot<ReportFn>(part, 0xa4u)(part, Shift(record, 0x30u), 0u);

    At<float>(frame, 0x30u) = At<float>(probe, 0xa4u);
    At<float>(frame, 0x34u) = At<float>(probe, 0xa8u);
    At<float>(frame, 0x38u) = At<float>(probe, 0xacu);

    At<float>(frame, 0x20u) = At<float>(probe, 0x98u);
    At<float>(frame, 0x24u) = At<float>(probe, 0x9cu);
    At<float>(frame, 0x28u) = At<float>(probe, 0xa0u);

    At<unsigned char>(frame, 0x5du) = 0u;

    // Off unless nfsmw_decomp.cfg said `collide`. This is the second way the
    // world stops a car -- the sweep against a world box -- and it shares no
    // code with the instance path that 0x0077AA30 serves, so a log holding one
    // of them says nothing about the other. Written where the answer is
    // already yes, with what this body has in hand.
    if (::nfs::CollideWatchOn()) {
        const float halfExtents[3] = {At<float>(source, 0x90u),
                                      At<float>(source, 0x94u),
                                      At<float>(source, 0x98u)};
        ::nfs::ReportBoxHit(self, source, two, halfExtents, distance);
    }
    return 1u;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00698ea0, nfs::attrib::RigidBody_ResolveWorldOBBCollision);
NFS_DIAGNOSTIC_CODE(0x00698ea0, nfs::attrib::RigidBody_ResolveWorldOBBCollision);
