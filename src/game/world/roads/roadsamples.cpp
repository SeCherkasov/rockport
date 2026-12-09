#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/world/original_data/objects.h"
#include "game/world/parameters/weather_parameter_slots.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
int NFS_THISCALL CellOffsetAt_74b5c0(void* self, float across, float down);
void NFS_THISCALL DragToward_74b760(void* self, float across, float down, float limit);
}  // namespace nfs::sweep19
namespace nfs::world {
float NFS_THISCALL FloatAt_73d7d0(void* self, int index);
}  // namespace nfs::world



// 0x00753D90, 1270 bytes, thiscall, `ret 0x8` -- `this` in ecx (`mov esi,ecx`
// at 0x00753DA4) and two stack words. Only the first of the two is ever read
// (at 0x00753D90 through `[esp+0x4]` and again at 0x00754026 through
// `[esp+0x44]`, which is the same slot after `sub esp,0x30` and four pushes);
// the second is named only by the `ret` operand. One caller, 0x006DE300.
//
// The frame is straight-line: no loop, and the only backward reference is the
// one the epilogue makes. The answer is 1 when a sample was published and 0
// when the record was empty (0x0075427B).
//
// Three parallel arrays are indexed by `request->[0x4] - 1`:
//   0x00905860, stride 48 -- the road record, and its `+0x0C` is the guard the
//     body opens with (0x00753DA6);
//   0x009058C0, stride 48 -- a second record of the same shape, guarded by its
//     own `+0x0C` at 0x009058CC (0x007540D6);
//   0x00905920, stride 0x1C -- a cell table whose `+0x0C` holds the table
//     pointer (0x0075408C).
// Each bank contains the two player-view slots initialized by its own startup entry.
//
// The eight numbers that make the sample are all read the same way
// (0x00753DDC through 0x00753F1B), and the shape is worth stating once: the
// record's `+0x0C` must be set, its `+0x18` must be set, and the sum of `+0x18`
// with the word at `record->[0x0C]->[0x10] + which` must be non-zero; the sum
// is then an address and the number is the float at it. Any of the three
// failing gives 0.0f -- either as `fld` of the zero at 0x00890968 or, for the
// three that go to the frame, as a plain `mov` of 0x00000000, which is the same
// word.
//
// Five of the eight go straight onto the register stack and are unloaded with
// one `fxch st(2)` and five `fstp` at 0x00753F21: the answer takes `which`
// 0x14, 0x18, 0x1C, 0x04 and 0x00 at +0x00, +0x04, +0x08, +0x0C and +0x10. The
// other three -- `which` 0x08, 0x0C and 0x10 -- are kept in the frame, turned
// into integers by the CRT's `_ftol` and packed into the word at +0x14 as
// `((a | 0xFFFF8000) << 8 | b) << 8 | c` (0x00753F31 onwards). The same packing
// is written twice more below, and the sign fill is what makes it a signed
// triple of three bytes.
//
// The override at 0x00753F61: with 0x009B0A70 set, all five floats and the
// packed word come from the block at 0x00903190 instead, and the three bytes
// that make the word also replace the three frame numbers -- 0x009031AC,
// 0x009031A8 and 0x009031A4 are combined into one word, split back into three
// bytes and converted with the unsigned `fild` fixup at 0x00891214. The bytes
// are masked to 0..255 first, so the fixup can never fire; it is what MSVC
// writes for `unsigned` and is kept as such. The store to the frame at
// 0x00753FBC is dead -- 0x00754094 overwrites the same slot before it is read.
//
// Then the blend weight (0x00754026): `request->[0x68]`, when set, offers
// `+0x28C`; a weight of exactly zero is replaced by `+0x290` scaled by a third
// (0x00894C30). The test at 0x00754051 is mask 0x44 with `jp`, so only "equal"
// falls into the replacement -- an unordered pair skips it, which is what
// `== 0.0f` does in C++ as well. The second test at 0x0075407E is mask 0x41
// with `jne`, so the body goes on only when the weight is strictly greater than
// zero and a not-a-number returns early: `!(weight > 0.0f)`.
//
// The cell table (0x00754087) is asked for the offset of the origin and the
// answer kept at its `+0x18`; the limit for the second record's drag is then
// the table's own float 0, or 50.0f when there is no table. The `test ecx,ecx`
// at 0x007540A4 repeats the one at 0x00754092 on the same value, so the branch
// it guards is unreachable and is not written out.
//
// The blend itself (0x007540E4): the second record is dragged to the same
// origin under that limit, its floats 0 through 7 are read, and each of the
// five answer floats and the three packed bytes is moved from what it holds
// towards the record's float by the weight. The complement `1.0f - weight` is
// stored by `fstp` at 0x007540FC and read back at every use, so it is the
// rounded value that multiplies; a slot forces that. Floats 2, 3 and 4 also go
// to `request->[0x68]` at +0x34A8, +0x34AC and +0x34B0 when it is there.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0074B760, `ret 0xC` -- thiscall, three stack words. Ours as
// nfs::sweep19::DragToward_74b760, hence CodeAt.
using DragFn = void NFS_THISCALL(void* self, float across, float down,
                                 float limit);

// 0x0074B5C0, `ret 0x8` -- thiscall, two stack words. Ours as
// nfs::sweep19::CellOffsetAt_74b5c0, hence CodeAt.
using CellOffsetFn = int NFS_THISCALL(void* self, float across, float down);

// 0x0073D7D0, `ret 0x4` -- thiscall, one stack word. The body ends on
// `fld DWORD PTR [eax]`, a plain float, so nothing is lost by taking it as one.
// Ours as nfs::world::FloatAt_73d7d0, hence CodeAt.
using FloatAtFn = float NFS_THISCALL(void* self, int index);


// 0x00753DDC and the seven copies after it.
float FieldOrZero(void* record, unsigned which) {
    void* const table = At<void*>(record, 0xc);
    if (table == nullptr) {
        return 0.0f;
    }
    const unsigned bias = At<unsigned>(record, 0x18);
    if (bias == 0u) {
        return 0.0f;
    }
    const unsigned where = At<unsigned>(At<void*>(table, 0x10), which) + bias;
    if (where == 0u) {
        return 0.0f;
    }
    return *reinterpret_cast<const float*>(where);
}

// 0x00753F40, 0x00754011 and 0x00754259: three bytes with the top filled.
int PackTriple(int high, int middle, int low) {
    // The original SHLs retain the low 32 bits, including the sign fill.
    const unsigned packed =
        (((static_cast<unsigned>(high) | ~0x7fffu) << 8) |
         static_cast<unsigned>(middle)) << 8 | static_cast<unsigned>(low);
    return __builtin_bit_cast(int, packed);
}

}  // namespace

int NFS_THISCALL PublishRoadSample_753d90(void* self, void* request, void*) {
    // 0x00753D98.
    const unsigned index =
        static_cast<unsigned>(static_cast<::nfs::render::SceneView*>(request)->index) - 1u;
    auto& parameters = WeatherParameterSlots();
    void* const road = &parameters.normalFog[index];
    if (At<void*>(road, 0xc) == nullptr) {
        return 0;
    }

    // 0x00753DB4.
    void* const placement = static_cast<::nfs::render::SceneView*>(request)->camera;
    const float originX = At<float>(placement, 0x40);
    const float originY = At<float>(placement, 0x44);
    ::nfs::Named<DragFn>(&::nfs::sweep19::DragToward_74b760)(road, originX, originY, 50.0f);

    // 0x00753DDC through 0x00753F1B, in the order the original reads them.
    const float atZero = FieldOrZero(road, 0x00);
    const float atFour = FieldOrZero(road, 0x04);
    float packedLow = FieldOrZero(road, 0x08);
    float packedMid = FieldOrZero(road, 0x0c);
    float packedHigh = FieldOrZero(road, 0x10);
    const float atFourteen = FieldOrZero(road, 0x14);
    const float atEighteen = FieldOrZero(road, 0x18);
    const float atOneC = FieldOrZero(road, 0x1c);

    // 0x00753F21.
    At<float>(self, 0x00) = atFourteen;
    At<float>(self, 0x04) = atEighteen;
    At<float>(self, 0x08) = atOneC;
    At<float>(self, 0x0c) = atFour;
    At<float>(self, 0x10) = atZero;

    // 0x00753F31.
    At<int>(self, 0x14) = PackTriple(::nfs::math::IntegerConversion::ToInt32(packedHigh),
                                     ::nfs::math::IntegerConversion::ToInt32(packedMid),
                                     ::nfs::math::IntegerConversion::ToInt32(packedLow));

    // 0x00753F61.
    if (NFS_OBJ(bss_009B0A70) != 0u) {
        At<float>(self, 0x00) = Global<float>(NFS_AT(data_00903190));
        At<float>(self, 0x04) = Global<float>(NFS_AT(data_00903194));
        At<float>(self, 0x08) = Global<float>(NFS_AT(data_00903198));
        At<float>(self, 0x0c) = Global<float>(NFS_AT(data_009031A0));
        At<float>(self, 0x10) = Global<float>(NFS_AT(data_0090319C));

        const unsigned combined =
            ((Global<unsigned>(NFS_AT(data_009031AC)) << 8) |
             NFS_OBJ(data_009031A8)) << 8 |
            NFS_OBJ(data_009031A4);
        const unsigned low = combined & 0xffu;
        const unsigned middle = (combined >> 8) & 0xffu;
        const unsigned high = (combined >> 16) & 0xffu;

        packedLow = static_cast<float>(low);
        packedMid = static_cast<float>(middle);
        packedHigh = static_cast<float>(high);

        At<float>(self, 0x0c) = Global<float>(NFS_AT(data_009031A0));
        At<int>(self, 0x14) = PackTriple(static_cast<int>(high),
                                         static_cast<int>(middle),
                                         static_cast<int>(low));
    }

    // 0x00754026.
    void* const owner = static_cast<::nfs::render::SceneView*>(request)->unknown68;
    float weight = owner != nullptr ? At<float>(owner, 0x28c) : 0.0f;
    if (weight == 0.0f) {
        const float spare = owner != nullptr ? At<float>(owner, 0x290) : 0.0f;
        // `fmul` then `fstp` at 0x0075406E: the product is rounded on its way
        // to the slot and the slot is what every later read sees.
        volatile float slot = spare * 0.3333333432674408f;
        weight = slot;
    }
    if (!(weight > 0.0f)) {
        return 1;
    }

    // 0x00754087.
    void* const cells = &parameters.fogBlendDistance[index];
    float limit = 50.0f;
    if (At<void*>(cells, 0xc) != nullptr) {
        At<int>(cells, 0x18) = ::nfs::Named<CellOffsetFn>(&::nfs::sweep19::CellOffsetAt_74b5c0)(
            At<void*>(cells, 0xc), originX, originY);
        limit = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(cells, 0);
    }

    // 0x007540D6.
    void* const blend = &parameters.rainFog[index];
    if (At<void*>(blend, 0xc) == nullptr) {
        return 1;
    }

    // 0x007540FC: `fstp` of the complement, read back at every use.
    volatile float restSlot = 1.0f - weight;
    const float rest = restSlot;

    ::nfs::Named<DragFn>(&::nfs::sweep19::DragToward_74b760)(blend, originX, originY, limit);

    // 0x0075410E onwards, in the order the original asks for them.
    const float curveZero = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 0);
    const float curveOne = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 1);
    const float curveTwo = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 2);
    const float curveThree = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 3);
    const float curveFour = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 4);
    const float curveSix = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 6);
    const float curveSeven = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 7);
    const float curveFive = ::nfs::Named<FloatAtFn>(&::nfs::world::FloatAt_73d7d0)(blend, 5);

    // 0x00754172 through 0x007541CD, each in the order the original multiplies.
    At<float>(self, 0x00) = static_cast<long double>(curveFive) * weight +
                            static_cast<long double>(rest) * At<float>(self, 0x00);
    At<float>(self, 0x04) = static_cast<long double>(rest) * At<float>(self, 0x04) +
                            static_cast<long double>(weight) * curveSix;
    At<float>(self, 0x08) = static_cast<long double>(rest) * At<float>(self, 0x08) +
                            static_cast<long double>(weight) * curveSeven;
    At<float>(self, 0x0c) = static_cast<long double>(rest) * At<float>(self, 0x0c) +
                            static_cast<long double>(weight) * curveOne;
    At<float>(self, 0x10) = static_cast<long double>(rest) * At<float>(self, 0x10) +
                            static_cast<long double>(weight) * curveZero;

    // 0x007541D0: the three packed bytes, blended and taken through the CRT.
    const int blendedLow =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(curveTwo) * weight +
                   static_cast<long double>(rest) * packedLow);
    const int blendedMid =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(curveThree) * weight +
                   static_cast<long double>(rest) * packedMid);
    const int blendedHigh =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(curveFour) * weight +
                   static_cast<long double>(rest) * packedHigh);

    // 0x0075421B: the same field, read a second time.
    void* const settled = static_cast<::nfs::render::SceneView*>(request)->unknown68;
    if (settled != nullptr) {
        At<int>(settled, 0x34a8) = ::nfs::math::IntegerConversion::ToInt32(curveTwo);
        At<int>(settled, 0x34ac) = ::nfs::math::IntegerConversion::ToInt32(curveThree);
        At<int>(settled, 0x34b0) = ::nfs::math::IntegerConversion::ToInt32(curveFour);
    }

    At<int>(self, 0x14) = PackTriple(blendedHigh, blendedMid, blendedLow);
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00753d90, nfs::world::PublishRoadSample_753d90);
NFS_DIAGNOSTIC_CODE(0x00753d90, nfs::world::PublishRoadSample_753d90);
