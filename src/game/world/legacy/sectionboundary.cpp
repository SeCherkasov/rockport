#include "game/time/published_clock_ticks.h"
#include "game/render/scene/model_renderer.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* MultiplyAdd2IntoFirst(float* result, const float* base, const float* direction, float amount);
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::world {
long double NFS_THISCALL TopologyCoordinate_GetElevation([[maybe_unused]] void* self, const float* source, [[maybe_unused]] void* first, [[maybe_unused]] void* second, unsigned char* hit);
}  // namespace nfs::world



// RenderVisibleSectionBoundary, zTrack.obj.

// 0x00728D40 -- walks the closed outline of a region and drops one element on
// the ground every four units along it.
//
// The outline is the second word onwards of the first argument: a signed byte
// count at +0x0A and that many two-float corners from +0x24, read as a ring --
// the corner the step is measured to is `(i + 1) % count`, which is where the
// `cdq; idiv` at 0x00728DA5 comes from. The distance already walked is carried
// across corners: the tail of one edge becomes the head of the next through
// `t -= length` at 0x00728F3F, so the spacing does not restart at a corner.
//
// Where the walk starts along the first edge is the only thing about this body
// that is not deterministic, and it is not a random number either: the
// millisecond counter at 0x00925AE8 is scaled by 65.536, truncated through the
// CRT's `_ftol`, cut to sixteen bits and read back as a fraction of four. The
// counter turns over every second, so the pattern shifts from one call to the
// next without a generator being asked.
//
// Each sample is taken twice against the ground probe at 0x00726F60. The first
// probe starts at 99999.1 and only asks whether anything is down there at all
// -- its answer is dropped by `fstp st(0)` at 0x00728E42 and the byte it fills
// is what decides. The second starts at 9999 and its answer is the height the
// element is placed at. A placement also has to pass 0x004FCAC0 about the
// owner, and only then is a transform taken out of the arena at 0x00915F84:
// identity with the sample point in its fourth row.
//
// The arena is a bump allocator and it is written out as the original has it,
// overflow included. A block that does not fit does not wrap: the flag at
// 0x00915F94 goes up, 0x00915F98 counts the sixty-four bytes that were wanted,
// and nothing is placed. A cursor that fits is stepped on whether or not it was
// null, and only a non-null one is written through.
//
// The widths are the part worth reading twice, because three of the four
// x87 stores here are `fst` rather than `fstp` and each one means the value
// went on being used at eighty bits:
//
//   * `fstp [esp+0x2c]` at 0x00728DBD rounds the edge's x step, and the
//     squaring below it reads those four bytes back twice;
//   * `fst [esp+0x30]` at 0x00728DC1 rounds the y step into the vector handed
//     to the normalise, but keeps the wide y on the register stack, and it is
//     the wide one that is squared (`fld st(1)`, `fmul st,st(2)`). So the edge
//     length is not symmetric in x and y, and writing it either way round
//     would be wrong on one of the two;
//   * `fst [esp+0x1c]` at 0x00728F21 rounds the advanced distance into the
//     slot the next sample reads, and compares the unrounded sum against the
//     edge length. The loop's entry test at 0x00728DE7 reads the slot, so the
//     first turn is decided on four bytes and every later one on eighty.
//
// The two comparisons against the edge length carry the same mask and opposite
// jumps -- `test ah,0x5` with `jp` at 0x00728DF7 to leave, `jnp` at 0x00728F2E
// to stay -- so an unordered comparison ends the walk from either place, which
// is what `!(t < length)` says and what `t >= length` would not.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3 over an expression already made of floats, and is not
// a reliable one over a wider expression either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline long double SquareRoot(long double value) {
    long double answer;
    __asm__("fsqrt" : "=t"(answer) : "0"(value));
    return answer;
}


// The block of locals the two probe calls are given the address of. MSVC laid
// these out one after another and passed `lea ecx,[esp+0x38]` -- the base of
// the block -- as the probe's `this`, which the probe never reads; the word at
// +0x14 is the one slot of the block nothing touches at all.
struct Block {
    float direction[2];  // [esp+0x28], [esp+0x2c]
    float low[3];        // [esp+0x30] .. [esp+0x38]
    float untouched;     // [esp+0x3c]
    float high[3];       // [esp+0x40] .. [esp+0x48]
};

// 0x00726F60 -- `ret 0x10` for its four words, with the block in ecx. The
// answer stays on the register stack: the first of the two calls drops it with
// `fstp st(0)` and the second stores it into four bytes.
using ProbeHeightFn = long double NFS_THISCALL(void* self, const float* source,
                                               void* first, void* second,
                                               unsigned char* hit);

// 0x0045F3C0 -- plain `ret`, two words taken back by the caller. Both words
// the original pushes are the same address: the vector is normalised in place,
// which is safe because the body reads both components before it writes
// either.
using NormaliseFn = void(float* destination, const float* source);

// 0x0045F610 -- plain `ret`, four words taken back by `add esp,0x10`.
using StepAlongFn = float*(float* destination, const float* base,
                           const float* direction, float amount);

// 0x004FCAC0 -- `ret 0x8`: two words of its own and the owner in ecx
// (`mov eax,[ecx+0x40]` is its first instruction).

// 0x006DA9B0 -- `ret 0x14` for five words, with the owner in ecx.

}  // namespace

// 0x00728D40, 541 bytes. cdecl: plain `ret`, and the two arguments are read as
// `[ebp+0x8]` and `[ebp+0xc]` with nothing taken back by the body.
void RenderVisibleSectionBoundary(void* outline, void* owner) {
    const long double seeded =
        static_cast<long double>(NFS_OBJ(publishedWorldClockTicks)) *
        0.0010000000474974513f * 65536.0f;
    const int offset = ::nfs::math::IntegerConversion::ToInt32(seeded) & 0xffff;

    volatile float walked = static_cast<float>(
        static_cast<long double>(offset) * 1.52587890625e-05f * 4.0f);

    int count = At<signed char>(outline, 0x0au);
    if (count <= 0) {
        return;
    }

    Block block;
    const float* corner = &At<float>(outline, 0x24u);
    int index = 0;

    do {
        ++index;
        const unsigned wrapped = static_cast<unsigned>(index % count);
        const float* const nextCorner =
            &At<float>(outline, 0x24u + wrapped * 8u);

        const long double stepY =
            static_cast<long double>(nextCorner[1]) - corner[1];
        const long double stepX =
            static_cast<long double>(nextCorner[0]) - corner[0];

        block.direction[0] = Narrow(stepX);
        block.direction[1] = Narrow(stepY);

        const float roundedX = block.direction[0];
        volatile float lengthSlot = static_cast<float>(
            SquareRoot(static_cast<long double>(roundedX) * roundedX +
                       stepY * stepY));

        ::nfs::Named<NormaliseFn>(&::nfs::math::NormalisePlanar)(block.direction,
                                                block.direction);

        if (walked < lengthSlot) {
            for (;;) {
                block.high[2] = 99999.1015625f;

                const float here = walked;
                ::nfs::Named<StepAlongFn>(&::nfs::math::MultiplyAdd2IntoFirst)(block.low, corner,
                                                        block.direction, here);
                block.high[0] = block.low[0];
                block.high[1] = block.low[1];

                unsigned char found = 0;
                ::nfs::Named<ProbeHeightFn>(&::nfs::world::TopologyCoordinate_GetElevation)(
                    &block, block.high, nullptr, nullptr, &found);

                if (found != 0) {
                    block.low[2] = 9999.0f;
                    block.low[2] =
                        Narrow(::nfs::Named<ProbeHeightFn>(&::nfs::world::TopologyCoordinate_GetElevation)(
                            &block, block.low, nullptr, nullptr, nullptr));

                    if (static_cast<::nfs::render::SceneView*>(owner)->ProjectedSphereSize(block.low, 1.0f) > 0) {
                        const unsigned cursor = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
                        const unsigned limit = Global<unsigned>(::nfs::render::FrameArenaLimitAddress());
                        const unsigned stepped = cursor + 0x40u;

                        if (stepped >= limit) {
                            Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1u;
                            Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) =
                                Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + 0x40u;
                        } else {
                            Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = stepped;
                            if (cursor != 0u) {
                                void* const transform =
                                    reinterpret_cast<void*>(cursor);

                                At<float>(transform, 0x00u) = 1.0f;
                                At<float>(transform, 0x04u) = 0.0f;
                                At<float>(transform, 0x08u) = 0.0f;
                                At<float>(transform, 0x0cu) = 0.0f;
                                At<float>(transform, 0x10u) = 0.0f;
                                At<float>(transform, 0x14u) = 1.0f;
                                At<float>(transform, 0x18u) = 0.0f;
                                At<float>(transform, 0x1cu) = 0.0f;
                                At<float>(transform, 0x20u) = 0.0f;
                                At<float>(transform, 0x24u) = 0.0f;
                                At<float>(transform, 0x28u) = 1.0f;
                                At<float>(transform, 0x2cu) = 0.0f;
                                At<float>(transform, 0x30u) = 0.0f;
                                At<float>(transform, 0x34u) = 0.0f;
                                At<float>(transform, 0x38u) = 0.0f;
                                At<float>(transform, 0x3cu) = 1.0f;

                                At<float>(transform, 0x34u) = block.low[1];
                                At<float>(transform, 0x30u) = block.low[0];
                                At<float>(transform, 0x38u) = block.low[2];
                                At<float>(transform, 0x3cu) = 1.0f;

                                ::nfs::render::ModelRenderer::PrepareVisibleElements(

                                    owner,

                                    reinterpret_cast<::nfs::render::SceneModel*>(NFS_OBJ(bss_009A3A6C)),

                                    transform,

                                    nullptr,

                                    0u,

                                    nullptr);
                            }
                        }
                    }
                }

                const long double advanced =
                    static_cast<long double>(walked) + 4.0f;
                walked = static_cast<float>(advanced);
                if (!(advanced < lengthSlot)) {
                    break;
                }
            }
        }

        walked = static_cast<float>(static_cast<long double>(walked) -
                                    lengthSlot);

        count = At<signed char>(outline, 0x0au);
        corner += 2;
    } while (index < count);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00728d40, nfs::world::RenderVisibleSectionBoundary);
NFS_DIAGNOSTIC_CODE(0x00728d40, nfs::world::RenderVisibleSectionBoundary);
