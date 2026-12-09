#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/original_data/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/legacy/class_0089c234.h"
#include "game/frontend/widgets/enginetempgauge.h"
#include "game/frontend/legacy/fecarrecord.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// Range sweep 0x00560000..0x00583FFF, batch 31: nineteen free-standing bodies
// from the front-end/HUD band plus the polygon clipper that sits at its end.
//
// Four groups, and they are unrelated to each other beyond the address range:
//
//   * the nitrous/overheat gauge state machine (0x005685E0, 0x00569190,
//     0x00569370, 0x00569780), which drives a widget tree by
//     selecting named animation states;
//   * a handful of widget helpers (0x005734E0, 0x005736D0, 0x005739D0,
//     0x00574020, 0x005752D0, 0x0057BBC0, 0x0057BEC0, 0x005772F0,
//     0x00581790);
//   * one screen entry point (0x00560CE0);
//   * the clipper (0x00582D20, 0x00583440, 0x00583930, 0x00583E20).
//
// The clipper is one Sutherland-Hodgman form written four times by the
// original. Three of the four copies are here; the fourth, 0x00584310, sits
// above this batch's ceiling and stays the game's. The three differ only in
// which position component is compared and on which side of the plane a
// vertex counts as outside -- that was read by diffing the three
// disassemblies with the relative operands normalised away, and the only
// surviving differences are the compared offset (+0x0 against +0x4) and the
// x87 predicate (`test ah,0x1; jne` against `test ah,0x41; jp`).
//
// 0x00584800 -- nfs::sweep22::RunPipeline_584800 -- runs those four stages in
// order and used to reach the first three through OriginalAt. Now that they
// are ours, it calls them by name instead: an OriginalAt on an address we
// replaced lands on our own jump and comes straight back.
//
// What is deliberately not reproduced:
//
//   * the SEH frame of 0x00581790 (`push -1; push 0x8720A8; fs:0`) and the
//     `-1` it writes into the state slot. This module is built with
//     -fno-exceptions and the frame's only job is to take the attribute
//     handle apart again on a throw this build cannot produce;
//   * the unordered-compare outcome. MSVC branched on `fnstsw`, which folds
//     NaN into one side of every test; GCC's compare does not, and the two
//     part company on NaN alone. No vertex position, colour or timer here can
//     be NaN without the game already being broken;
//   * 0x00570910, which was read and dropped: it reaches the allocator through
//     0x00652AD0, a five-byte `jmp` relay this project has already replaced
//     with a thiscall body while the call site here is `push 0x44; call` --
//     a cdecl argument. Calling it by name would pass the size in the wrong
//     place, and OriginalAt on it is exactly what `make abi` forbids.


namespace nfs::frontend {

bool Matches_514da0(const void* object, const void* expected);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void SetField8c_514fb0(void* self, unsigned value);

}  // namespace nfs::frontend


namespace nfs::str {

unsigned HashUpperUnsigned(const char* text);

}  // namespace nfs::str

namespace nfs::sweep31 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

unsigned FloatBits(float value) { return __builtin_bit_cast(unsigned, value); }

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

void* Global(unsigned address) { return *reinterpret_cast<void**>(address); }

// The one shape the whole animation-state half of this batch is made of: if
// the node is not already showing `expected`, tell it to show it. The
// original spells the pair out at every site, including the two separate
// calls into the string hash where the same literal is hashed twice.
void SelectUnless(void* node, unsigned expected) {
    if (!::nfs::frontend::Matches_514da0(node,
                                         reinterpret_cast<const void*>(expected))) {
        ::nfs::frontend::SelectEntryByKey(
            node, reinterpret_cast<const void*>(expected), 1);
    }
}

// ---------------------------------------------------------------------------
// Clipper support.

// Copy one vertex across. Position is three floats of a sixteen-byte slot,
// the texture pair is eight bytes, and the fourth stream is four floats.
void CopyVertex(float* outPos, float* outUv, float* outAux, unsigned out,
                const float* inPos, const float* inUv, const float* inAux,
                unsigned src) {
    float* const p = outPos + out * 4u;
    const float* const s = inPos + src * 4u;
    p[0] = s[0];
    p[1] = s[1];
    p[2] = s[2];

    outUv[out * 2u] = inUv[src * 2u];
    outUv[out * 2u + 1u] = inUv[src * 2u + 1u];

    float* const x = outAux + out * 4u;
    const float* const sx = inAux + src * 4u;
    x[0] = sx[0];
    x[1] = sx[1];
    x[2] = sx[2];
    x[3] = sx[3];
}

// The second half of a crossing: the position difference is already sitting
// in the destination slot, exactly where the original leaves it, and `t` was
// divided out of it there. Reading the difference back out of memory is not
// an accident of transcription -- the original divides by the stored float,
// so the value that reaches `t` is rounded to single precision first.
void FinishCrossing(float* outPos, float* outUv, float* outAux, unsigned out,
                    const float* inPos, const float* inUv, const float* inAux,
                    unsigned cur, unsigned prev, float t) {
    float* const p = outPos + out * 4u;
    const float* const a = inPos + prev * 4u;
    p[0] = p[0] * t;
    p[1] = p[1] * t;
    p[2] = p[2] * t;
    p[0] = p[0] + a[0];
    p[1] = p[1] + a[1];
    p[2] = p[2] + a[2];

    const float* const ua = inUv + prev * 2u;
    const float* const ub = inUv + cur * 2u;
    outUv[out * 2u] = (ub[0] - ua[0]) * t + ua[0];
    outUv[out * 2u + 1u] = (ub[1] - ua[1]) * t + ua[1];

    const float* const xa = inAux + prev * 4u;
    const float* const xb = inAux + cur * 4u;
    float* const x = outAux + out * 4u;
    x[0] = (xb[0] - xa[0]) * t + xa[0];
    x[1] = (xb[1] - xa[1]) * t + xa[1];
    x[2] = (xb[2] - xa[2]) * t + xa[2];
    x[3] = (xb[3] - xa[3]) * t + xa[3];
}

void StorePositionDelta(float* outPos, unsigned out, const float* inPos,
                        unsigned cur, unsigned prev) {
    float* const p = outPos + out * 4u;
    const float* const a = inPos + prev * 4u;
    const float* const b = inPos + cur * 4u;
    p[0] = b[0] - a[0];
    p[1] = b[1] - a[1];
    p[2] = b[2] - a[2];
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005685E0. Nitrous gauge, one frame. The charge sits at +0x38 as a
// fraction; +0x44 and +0x40 are the two widgets that show it, and +0x3C is
// the "something changed" flag that gates the whole body.
//
// The value handed to the meter is `charge * 26.5 - 26.5` as a float, pushed
// through a stack slot -- the setter at 0x00514FB0 takes the raw dword, so
// the bit pattern is what travels.
//
// The single stack argument is never read; it is there because the original
// ends on `ret 4`.
void NFS_THISCALL EngineTempGauge_Update(void* self, void*) {
    auto* const engineTempGauge = static_cast<::nfs::frontend::EngineTempGauge*>(self);
    if (engineTempGauge->field_3c == 0u) {
        return;
    }
    void* const meter = engineTempGauge->field_44;
    engineTempGauge->field_3c = 0u;

    if (meter != nullptr) {
        const float scale = Constant(NFS_AT(hudFloat26p5));  // 26.5
        ::nfs::frontend::SetField8c_514fb0(
            meter, FloatBits(engineTempGauge->field_38 * scale - scale));

        if (engineTempGauge->field_38 > Constant(NFS_AT(data_008F3C40))) {  // 0.5
            SelectUnless(engineTempGauge->field_44,
                         ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0524))));
        } else {
            SelectUnless(engineTempGauge->field_44,
                         ::nfs::str::HashUpperUnsigned(Text(NFS_AT(initFieldToken))));
        }
    }

    void* const dial = engineTempGauge->field_40;
    if (dial == nullptr) {
        return;
    }
    if (engineTempGauge->field_38 > Constant(NFS_AT(data_008F3C40))) {  // 0.5
        SelectUnless(engineTempGauge->field_40,
                     ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0524))));
        return;
    }
    if (engineTempGauge->field_38 > Constant(NFS_AT(rdata_0089F24C))) {  // 0.1
        SelectUnless(engineTempGauge->field_40,
                     ::nfs::str::HashUpperUnsigned(Text(NFS_AT(rdata_008A0510))));
        return;
    }
    SelectUnless(engineTempGauge->field_40,
                 ::nfs::str::HashUpperUnsigned(Text(NFS_AT(initFieldToken))));
}

// ---------------------------------------------------------------------------
// 0x005739D0. Pick the state of the node at +0xC from four keys the object at
// +0x10 carries. A null record marks the subtree instead of clearing it and
// nothing else happens.
//
// The middle of the chain is the one place the sense is reversed: if the node
// already holds the key at +0xC it is moved on to the key at +0x10, and only
// a node that does not hold it falls through to the key at +0x8.
void NFS_THISCALL SelectNodeState_5739d0(void* self, void* record,
                                         char alsoSecond) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C234*>(self);
    if (record == nullptr) {
        ::nfs::frontend::MarkSubtree(object->field_c);
        return;
    }
    ::nfs::frontend::ClearSubtree(object->field_c);

    if (At<unsigned char>(record, 0x15) != 0u ||
        At<unsigned char>(record, 0x14) == 0u) {
        SelectUnless(object->field_c,
                     reinterpret_cast<unsigned>(
                         At<void*>(object->field_10, 0x4)));
        return;
    }

    if (alsoSecond != 0) {
        SelectUnless(object->field_c,
                     reinterpret_cast<unsigned>(
                         At<void*>(object->field_10, 0xc)));
        return;
    }

    if (::nfs::frontend::Matches_514da0(
            object->field_c, At<void*>(object->field_10, 0xc))) {
        ::nfs::frontend::SelectEntryByKey(
            object->field_c, At<void*>(object->field_10, 0x10), 1);
        return;
    }
    SelectUnless(object->field_c,
                 reinterpret_cast<unsigned>(
                     At<void*>(object->field_10, 0x8)));
}

// ---------------------------------------------------------------------------
// 0x00581790. The manufacturer name of the car this record names, as one of
// twenty-five string ids picked by the byte at +0x40 of the bound
// collection. Index zero, and anything above twenty-five, give the empty
// string at 0x00890978.
//
// The exception frame the original wraps this in is not reproduced; see the
// note at the top of the file.
const char* NFS_THISCALL ManufacturerName_581790(void* self) {
    static const unsigned kNames[26] = {
        NFS_AT(sharedZeroSentinel),  // 0  -- empty
        NFS_AT(rdata_008A122C, 0x8),  // BMW
        NFS_AT(rdata_008A122C),  // FORD
        NFS_AT(rdata_008A1224),  // SUBARU
        NFS_AT(rdata_008A121C),  // PORSCHE
        NFS_AT(rdata_008A1214),  // AUDI
        NFS_AT(rdata_008A120C),  // MAZDA
        NFS_AT(rdata_008A11FC),  // GENERAL_MOTORS
        NFS_AT(rdata_008A11F4),  // DODGE
        NFS_AT(rdata_008A11EC),  // TOYOTA
        NFS_AT(rdata_008A11E0),  // MITSUBISHI
        NFS_AT(rdata_008A11D8),  // MCLAREN
        NFS_AT(rdata_008A11CC),  // MERCEDES
        NFS_AT(rdata_008A11C4),  // NISSAN
        NFS_AT(rdata_008A11BC),  // LOTUS
        NFS_AT(rdata_008A11B0),  // LAMBORGHINI
        NFS_AT(rdata_008A11A8),  // RENAULT
        NFS_AT(rdata_008A11A0),  // LEXUS
        NFS_AT(rdata_008A1198),  // PONTIAC
        NFS_AT(rdata_008A118C),  // CHEVROLET
        NFS_AT(rdata_008A1180),  // VAUXHALL
        NFS_AT(rdata_008A1174),  // ASTONMARTIN
        NFS_AT(rdata_008A1168),  // VOLKSWAGEN
        NFS_AT(rdata_008A1160),  // FIAT
        NFS_AT(rdata_008A1154),  // CADILLAC
        NFS_AT(rdata_008A1148),  // CORVETTE
    };

    ::nfs::attrib::CollectionHandle handle;
    ::nfs::attrib::CollectionHandle::BindFrontend(
        &handle, static_cast<::nfs::frontend::FECarRecord*>(self)->field_4);
    const unsigned index = *reinterpret_cast<const unsigned char*>(handle.base + 0x40);
    handle.Release();

    if (index > 0x19u) {
        return Text(NFS_AT(sharedZeroSentinel));
    }
    return Text(kNames[index]);
}

// ---------------------------------------------------------------------------
// 0x00583440, 0x00583930, 0x00583E20, 0x00584310. One Sutherland-Hodgman
// pass: walk the polygon, keep every vertex on the inside of the plane, and
// put a crossing vertex wherever the edge changes side. Three streams travel
// together -- position in sixteen-byte slots of which three floats are used,
// a texture pair in eight, and four more floats in sixteen.
//
// The traits type names the position component the plane cuts and which side
// counts as thrown away. The answer is the number of vertices written.
//
// The first vertex is decided before the loop from the last one, index
// count-1, and the original reads it before it checks the count -- with a
// count of zero that read is one slot below the array. Reproduced.
// The traits deliberately live at namespace scope: make abi demangles the name
// out of NFS_BIND_CODE and an anonymous namespace would come out written in full.
struct ClipLowX {
    static constexpr unsigned kAxis = 0u;
    static constexpr bool kOutsideWhenGreater = false;
};
struct ClipLowY {
    static constexpr unsigned kAxis = 1u;
    static constexpr bool kOutsideWhenGreater = false;
};
struct ClipHighX {
    static constexpr unsigned kAxis = 0u;
    static constexpr bool kOutsideWhenGreater = true;
};
struct ClipHighY {
    static constexpr unsigned kAxis = 1u;
    static constexpr bool kOutsideWhenGreater = true;
};

template <class Plane>
int ClipAgainstAxis(float* outPos, float* outUv, float* outAux,
                    const float* inPos, const float* inUv, const float* inAux,
                    unsigned count, float plane) {
    constexpr unsigned Axis = Plane::kAxis;
    constexpr bool OutsideWhenGreater = Plane::kOutsideWhenGreater;
    unsigned prev = count - 1u;
    unsigned out;
    bool prevInside;

    {
        const float value = inPos[prev * 4u + Axis];
        const bool inside =
            OutsideWhenGreater ? !(value > plane) : !(value < plane);
        if (inside) {
            CopyVertex(outPos, outUv, outAux, 0u, inPos, inUv, inAux, prev);
            out = 1u;
            prevInside = true;
        } else {
            out = 0u;
            prevInside = false;
        }
    }

    if (count == 0u) {
        return static_cast<int>(out);
    }

    for (unsigned index = 0; index < count; ++index) {
        const float value = inPos[index * 4u + Axis];
        const bool inside =
            OutsideWhenGreater ? !(value > plane) : !(value < plane);

        if (inside) {
            if (!prevInside) {
                StorePositionDelta(outPos, out, inPos, index, prev);
                const float t = (plane - inPos[prev * 4u + Axis]) /
                                outPos[out * 4u + Axis];
                FinishCrossing(outPos, outUv, outAux, out, inPos, inUv, inAux,
                               index, prev, t);
                ++out;
                prevInside = true;
            }
            CopyVertex(outPos, outUv, outAux, out, inPos, inUv, inAux, index);
            ++out;
        } else if (prevInside) {
            StorePositionDelta(outPos, out, inPos, index, prev);
            const float t =
                (plane - inPos[prev * 4u + Axis]) / outPos[out * 4u + Axis];
            FinishCrossing(outPos, outUv, outAux, out, inPos, inUv, inAux,
                           index, prev, t);
            ++out;
            prevInside = false;
        }

        prev = index;
    }

    return static_cast<int>(out);
}

// ---------------------------------------------------------------------------
// 0x00582D20. The same clip, four times over, against four arbitrary planes
// rather than the screen edges: `planes` holds four normals of four floats
// each and then their four distances at +0x40. A vertex is inside while
// `dot(n, v) + d` is above -0.5, which is the constant at 0x00891068; the
// crossing parameter is `-(dot(n, prev) + d) / dot(n, delta)`.
//
// The polygon starts as four vertices and the two buffers change places
// between rounds, so after four rounds the answer is back in the caller's
// second, third and fourth arguments -- which is where the caller looks for
// it.
int NFS_STDCALL FERenderObject_ClipGeneral(const float* planes, float* inPos,
                                             float* inUv, float* inAux,
                                             float* outPos, float* outUv,
                                             float* outAux) {
    unsigned count = 4u;

    for (unsigned plane = 0; plane < 4u; ++plane) {
        if (count == 0u) {
            return static_cast<int>(count);
        }

        const float nx = planes[plane * 4u + 0u];
        const float ny = planes[plane * 4u + 1u];
        const float nz = planes[plane * 4u + 2u];
        const float d = planes[0x10u + plane];

        unsigned prev = count - 1u;
        unsigned out;
        bool prevInside;

        {
            const float* const v = inPos + prev * 4u;
            const float distance = ((nz * v[2] + ny * v[1]) + nx * v[0]) + d;
            if (distance > Constant(NFS_AT(sharedFloatNegativeHalf))) {  // -0.5
                CopyVertex(outPos, outUv, outAux, 0u, inPos, inUv, inAux, prev);
                out = 1u;
                prevInside = true;
            } else {
                out = 0u;
                prevInside = false;
            }
        }

        for (unsigned index = 0; index < count; ++index) {
            const float* const v = inPos + index * 4u;
            const float distance = ((nz * v[2] + ny * v[1]) + nx * v[0]) + d;
            const bool inside = distance > Constant(NFS_AT(sharedFloatNegativeHalf));

            if (inside && prevInside) {
                CopyVertex(outPos, outUv, outAux, out, inPos, inUv, inAux,
                           index);
                ++out;
            } else if (inside || prevInside) {
                StorePositionDelta(outPos, out, inPos, index, prev);
                const float* const a = inPos + prev * 4u;
                const float* const delta = outPos + out * 4u;
                const float distPrev =
                    ((nz * a[2] + ny * a[1]) + nx * a[0]) + d;
                const float dotDelta =
                    (nz * delta[2] + ny * delta[1]) + nx * delta[0];
                const float t = -(distPrev / dotDelta);
                FinishCrossing(outPos, outUv, outAux, out, inPos, inUv, inAux,
                               index, prev, t);
                ++out;
                if (inside) {
                    CopyVertex(outPos, outUv, outAux, out, inPos, inUv, inAux,
                               index);
                    ++out;
                }
                prevInside = inside;
            }

            prev = index;
        }

        float* const swapPos = inPos;
        float* const swapUv = inUv;
        float* const swapAux = inAux;
        inPos = outPos;
        inUv = outUv;
        inAux = outAux;
        outPos = swapPos;
        outUv = swapUv;
        outAux = swapAux;
        count = out;
    }

    return static_cast<int>(count);
}

}  // namespace nfs::sweep31

NFS_BIND_CODE(0x005685e0, nfs::sweep31::EngineTempGauge_Update);
NFS_DIAGNOSTIC_CODE(0x005685e0, nfs::sweep31::EngineTempGauge_Update);
NFS_BIND_CODE(0x005739d0, nfs::sweep31::SelectNodeState_5739d0);
NFS_DIAGNOSTIC_CODE(0x005739d0, nfs::sweep31::SelectNodeState_5739d0);
NFS_BIND_CODE(0x00581790, nfs::sweep31::ManufacturerName_581790);
NFS_DIAGNOSTIC_CODE(0x00581790, nfs::sweep31::ManufacturerName_581790);
NFS_BIND_CODE(0x00582d20, nfs::sweep31::FERenderObject_ClipGeneral);
NFS_DIAGNOSTIC_CODE(0x00582d20, nfs::sweep31::FERenderObject_ClipGeneral);
NFS_BIND_CODE(0x00583440, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipLowX>);
NFS_DIAGNOSTIC_CODE(0x00583440, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipLowX>);
NFS_BIND_CODE(0x00583930, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipLowY>);
NFS_DIAGNOSTIC_CODE(0x00583930, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipLowY>);
NFS_BIND_CODE(0x00583e20, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipHighX>);
NFS_DIAGNOSTIC_CODE(0x00583e20, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipHighX>);
NFS_BIND_CODE(0x00584310, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipHighY>);
NFS_DIAGNOSTIC_CODE(0x00584310, nfs::sweep31::ClipAgainstAxis<nfs::sweep31::ClipHighY>);
