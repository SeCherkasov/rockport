#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_float_operands.h"
#include <cstddef>

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Picking the neighbour a directional move should land on.
//
// 0x005B9640 is what answers "what is up from here" in a list of on-screen
// things. It projects the thing you are on into two dimensions, then projects
// every other thing in the list and scores it by two quantities at once: how
// far away it is, and how well the direction to it lines up with the direction
// you asked for. The best score wins; if nothing scores better than the
// sentinel at 0x008A2D4C, nothing is returned.
//
// The projection is 0x005B3DF0, thiscall with `ret 0xc`, which fills two
// floats. It is not restored, so it is reached by address.
//
// The search can run from five positions: the origin and four offsets.
// The origin always runs; the caller's lane mask enables the other probes.
//
// -- what is narrowed and what is not -------------------------------------
//
// Three values cross a four-byte store in the original and so must cross one
// here: the distance (`fst`, which keeps the wide value for the comparison
// that follows but hands the narrowed one to the division below it), the x
// component of the unit vector, and the score. Everything between them is one
// expression on the register stack.
//
// The distance is the one to watch. `fst DWORD PTR [esp+0x10]` narrows and
// keeps, so the tolerance comparison sees the wide value and the reciprocal
// below sees the narrow one. Written as one variable those would be the same
// number, and on most inputs they are; they are two variables here because the
// original made them two.
//
// -- the comparisons ------------------------------------------------------
//
//   test ah,0x5  / jnp  -- odd parity on "less", so the jump is C++ `<` and
//                          the fall-through its negation, NaN included.
//   test ah,0x5  / jp   -- the same mask the other way: fall-through is `<`.
//   test ah,0x1  / jne  -- ZF only when C0 is clear, so the fall-through is
//                          C++ `>=` -- false for a NaN, which is why a NaN
//                          aim is neither squared nor scored.

namespace nfs::frontend {
namespace {

struct NavigationVector {
    float x;
    float y;
};
static_assert(sizeof(NavigationVector) == 8);
static_assert(offsetof(NavigationVector, y) == 4);

constexpr unsigned kProbeBegin = 8;
constexpr unsigned kProbeCount = 5;
unsigned probeLaneMasks[kProbeCount] = {3u, 1u, 1u, 2u, 2u};

// In the retail image an individual float label split the first direction.
// Keep all pairs together, including the five probes and the preserved tail.
NavigationVector navigationVectors[32] = {
    // Eight direction vectors.
    {0.0f, -1.0f}, {0.70711f, -0.70711f}, {1.0f, 0.0f},
    {0.70711f, 0.70711f}, {0.0f, 1.0f}, {-0.70711f, 0.70711f},
    {-1.0f, 0.0f}, {-0.70711f, -0.70711f},
    // Five positions from which to probe the widget list.
    {0.0f, 0.0f}, {640.0f, 0.0f}, {-640.0f, 0.0f},
    {0.0f, 480.0f}, {0.0f, -480.0f},
    // Remaining retail entries.
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f},
};
static_assert(sizeof(navigationVectors) == 0x100);

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The bit pattern the original writes as an immediate, 1e30f. It is the score
// nothing can beat, and it has no address to be read from.
inline float FromBits(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// `fsqrt`, not the library root: there is no libm beside the game, and GCC
// will not emit the instruction on its own while it still owes errno an
// answer.
inline long double SquareRoot(long double value) {
    long double root;
    __asm__("fsqrt" : "=t"(root) : "0"(value));
    return root;
}

// 0x005B3DF0: `void Project(List* self, void* item, void* context,
//                           float out[2])`, thiscall, `ret 0xc`.
using ProjectFn = void NFS_THISCALL(void* self, void* item, void* context,
                                    float* out);
constexpr unsigned kProject = 0x005b3df0u;

}  // namespace

// 0x005B9640: `void* FindNearestAlongAxis(List* self, void* origin, int axis,
//                                         void* context, unsigned lanes)`
//
// thiscall, `ret 0x10`, answer in eax: the chosen item, or null.
//
// The list is a pointer array at +0x00 with its length at +0x04, and both are
// re-read on every turn of the inner loop -- the projection is a call into
// code this side has not restored, and the original does not assume it left
// the list alone.
//
// An item is passed over when the flag 0x04000000 is set in its word at +0x1C,
// and when it is the one the caller is standing on.
//
// The score is not a distance. The direction to the candidate is turned into a
// unit vector and dotted with the vector for the requested axis;
// that dot is squared when it is not negative, which sharpens the preference
// for things straight ahead without changing their order, and left alone when
// it is negative, which keeps things behind you ordered worst-first. A dot
// below the threshold at 0x008910F0 is rejected outright by scoring the
// sentinel. What survives is scored as distance plus the shortfall from a
// perfect line-up, weighted by 0x008970CC -- so a thing slightly off-axis has
// to be nearer to win.
void* NFS_THISCALL FindNearestAlongAxis_5b9640(void* self, void* origin,
                                               int axis, void* context,
                                               unsigned lanes) {
    float from[2] = {0.0f, 0.0f};
    float probe[2] = {0.0f, 0.0f};

    ::nfs::CodeAt<ProjectFn>(kProject)(self, origin, context, from);

    float best = FromBits(0x7149f2cau);
    unsigned bestIndex = 0;

    const unsigned* guards = probeLaneMasks;
    const NavigationVector* vectors = navigationVectors;
    // Keep the table reads in the search, including the origin's zero offsets.
    __asm__("" : "+r"(guards), "+r"(vectors));
    const NavigationVector* const probes = vectors + kProbeBegin;

    for (unsigned lane = 0; lane < kProbeCount; ++lane) {
        if (lane != 0 && (guards[lane] & lanes) == 0) {
            continue;
        }
        const NavigationVector& offset = probes[lane];

        const unsigned length = At<unsigned>(self, 0x04);
        float target[2];
        target[0] = static_cast<long double>(from[0]) + offset.x;
        target[1] = static_cast<long double>(from[1]) + offset.y;
        if (length == 0) {
            continue;
        }

        unsigned index = 0;
        for (;;) {
            void* const* const items = At<void* const*>(self, 0x00);
            void* const item = items[index];

            if ((At<unsigned>(item, 0x1c) & 0x4000000u) == 0 && origin != item) {
                ::nfs::CodeAt<ProjectFn>(kProject)(self, item, context, probe);

                const long double alongX =
                    static_cast<long double>(probe[0]) - target[0];
                const long double alongY =
                    static_cast<long double>(probe[1]) - target[1];
                const long double reach =
                    SquareRoot(alongY * alongY + alongX * alongX);
                const float distance = static_cast<float>(reach);

                if (!(reach < NFS_OBJ(sharedGeometryEpsilon))) {
                    const long double inverse =
                        Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / distance;
                    const float unitX = static_cast<float>(alongX * inverse);
                    const long double unitY = alongY * inverse;

                    const NavigationVector& direction = vectors[axis];
                    long double aim = unitY * direction.y + Wide(unitX) * direction.x;
                    if (aim >= NFS_OBJ(sharedFloatZero)) {
                        aim = aim * aim;
                    }

                    long double score;
                    if (aim >= NFS_OBJ(sharedFloatQuarter)) {
                        score = (NFS_OBJ(sharedUnitAndBaseInterface, .unity) - aim) *
                                    NFS_OBJ(sharedNumeric200) +
                                distance;
                    } else {
                        score = NFS_OBJ(rdata_008A2D4C, .field_00);
                    }

                    if (score < best) {
                        best = static_cast<float>(score);
                        bestIndex = index;
                    }
                }
            }

            ++index;
            if (index >= At<unsigned>(self, 0x04)) {
                break;
            }
        }
    }

    if (best < NFS_OBJ(rdata_008A2D4C, .field_00)) {
        void* const* const items = At<void* const*>(self, 0x00);
        return items[bestIndex];
    }
    return nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b9640, nfs::frontend::FindNearestAlongAxis_5b9640);
NFS_DIAGNOSTIC_CODE(0x005b9640, nfs::frontend::FindNearestAlongAxis_5b9640);
