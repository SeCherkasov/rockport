#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/vectors/vector_transform.h"
#include "game/frontend/resources/geometry_slot_pools.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/ferenderobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);
}  // namespace nfs::render
namespace nfs::sweep31 {
}  // namespace nfs::sweep31



// 0x00591460, 1433 bytes. thiscall over twelve stack words: `mov ebx,ecx` at
// 0x00591489 and `ret 0x30` at both exits. Its three callers are already
// ours -- 0x00599DB0, 0x0059A500 and 0x0059A790 in frontend/
// scaledquadtarget.cpp -- and all three declare it `void`, so nothing reads
// what the original leaves in eax.
//
// Routing: three callers in frontend (weight 2 each) and one callee,
// 0x00582660 in frontend/quadslot.cpp (0.5), against four callees still in
// unknown/ (0.5 each) and two in the hubs msvc and memory, which do not
// witness. The leader's share is 6.5 of 8.5, that is 0.76.
//
// The MSVC exception frame is not reproduced. `push 0xffffffff; push
// 0x87299E; mov eax,fs:0x0; push eax; mov fs:0x0,esp` opens the body, the
// state word at [esp+0x2AC] is written twice (0x005918BA and 0x005919A7) and
// restored at both exits; this module is built with -fno-exceptions and every
// one of those stores is a write no one reads.
//
// The frame is six buffers of the polygon clipper plus three small slots.
// With E for the stack pointer as it stands after the three register pushes,
// they are: E+0x20 the second uv array (0x40 bytes), E+0x60 the first uv
// array, E+0xA0 the first position array (eight vertices of four floats),
// E+0x120 the first colour array, E+0x1A0 the second colour array and
// E+0x220 the second position array. Every one of them ends exactly where the
// next begins, and the last ends at E+0x2A0, four bytes below the exception
// record -- which is how the vertex ceiling of eight is known.
//
// What the body does:
//
//  * When the eleventh word is null (0x0059148F) it forwards the other eleven
//    verbatim to 0x00582660 -- our nfs::frontend::AppendQuadOneStage_582660,
//    whose `ret 0x2C` counts them from the other side -- and returns.
//
//  * Otherwise it lays the quad out as four corners (x0,y0), (x1,y0),
//    (x1,y1), (x0,y1), each carrying the same z, and four texture pairs
//    (u0,v0), (u1,v0), (u1,v1), (u0,v1) -- the same corner order as
//    quadslot.cpp.
//
//  * The sixteen bytes the tenth word points at become four colours of four
//    floats: each byte is widened by `fild`, multiplied by the 1/255 at
//    0x00899DD0 and rounded down to a float by `fstp`. The rounding is
//    forced here with a volatile slot, because at -O3 a float name does not
//    narrow an expression that is already wide.
//
//  * Each corner is then transformed in place against the matrix at self+0x30
//    by the relay at 0x0045ED20 -- five bytes of `jmp` to 0x006BD940, the
//    wrapper of D3DXVec3Transform, which takes the matrix second where the
//    import takes it third. The transform answers a D3DXVECTOR4, so sixteen
//    bytes are written each time; that is why the corners are spaced by
//    sixteen and why their fourth word is the 1.0f the import puts there.
//    Unlike quadslot.cpp this body does not put the incoming z back
//    afterwards.
//
//  * Bit 0 of the eleventh word's +0x50 (0x00591785) chooses the clipper:
//    set goes to 0x00584800, clear to 0x00582D20. Both are `ret 0x1C` over
//    seven stack words and both answer a vertex count. The `mov ecx,ebx` at
//    0x005917B7 puts the batch in ecx, and neither body reads it.
//
//  * Zero vertices end the body. Otherwise each surviving colour is folded
//    back into four bytes -- `fmul` by the 255.0f at 0x00899DD8 and
//    `call 0x007C4B80`, which is _ftol -- and the bytes land in the buffer at
//    E+0x20, four per vertex. The multiplication stays wide between the
//    `fld` and the call, so the value handed to _ftol is written here as a
//    `long double` and pushed with `fldt`.
//
//  * The clipped polygon is then a fan: count-2 triangles, each emitted as
//    one slot of the pool whose fourth corner repeats its third. When the
//    count is exactly two there is no triangle and the body leaves
//    (0x0059184C).
//
// Where a slot comes from is the same three-way decision quadslot.cpp
// describes: the shared object at [0x0091CFA0] while its +0x18 and +0x2C
// differ, otherwise a pool of its own at [0x0091CFA4], built on first use as
// 0x200 blocks of 0xC0 bytes named by the string at 0x008A0788 --
// 'FERenderEPolySlotPoolOverflow' -- with bit 2 of its +0x14 cleared. A slot
// that came back non-null has its sub-object at node+0x10 reset by 0x006C0A30
// and its +0xB4 zeroed; the write to +0xB0 and everything after it stand
// below the `je` at 0x005918C5, so the original makes them through a null
// pointer when the pool is exhausted. That null is proven by a branch, so it
// goes through nfs::Opaque here.
//
// Two things the original distinguishes and we cannot. First, it copies each
// vertex's x with `mov` and its y and z through the coprocessor; the
// difference shows only on a signalling not-a-number, which the trip through
// x87 would quiet, and the same concession is already written down in
// frontend/quadslot.cpp and math/headingbasis.cpp. Second, the `fst` at
// 0x005919BE and the `fstp` at 0x005919C7 put one and the same value into
// node+0x68 and node+0x70, which is one x87 store and one register copy here.
//
// One thing that stays unproven. The body reads its clipped positions and
// texture pairs out of the arrays it handed in as the second and third words
// (E+0xA0 and E+0x60) but its clipped colours out of the seventh (E+0x1A0),
// not the fourth. Both clippers swap their two buffer sets between rounds and
// run four rounds, so all three should have come back to the incoming set.
// This side reproduces the addresses the original names and nothing more.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00899DD0 holds 1/255 and 0x00899DD8 holds 255.0f. Named by address so
// that the constants the original carries stay the constants we carry.
constexpr auto kByteToUnit = NFS_DATA_LOCATION(sharedUnsignedByteNormalizationScale);
constexpr auto kUnitToByte = NFS_DATA_LOCATION(sharedUnsignedByteMaximum);

// The name of the fallback pool, at 0x008A0788 in .rdata.

// How many vertices the six buffers hold. The frame says eight and the
// original trusts the clipper not to answer more.
constexpr unsigned kCeiling = 8u;

// 0x00582660: the one-stage quad of frontend/quadslot.cpp. thiscall,
// `ret 0x2C`, eleven stack words, answers the slot it filled.
using AppendQuadFn = void* NFS_THISCALL(void* self, float x0, float y0,
                                        float x1, float y1, float z, float u0,
                                        float v0, float u1, float v1,
                                        const unsigned* colours,
                                        void* trailing);

// The far end of the 0x0045ED20 relay: cdecl, three words, destination
// first, matrix second. The destination must have room for four floats.

// 0x00584800 and 0x00582D20: the two polygon clippers. Both stdcall over
// seven stack words, `ret 0x1C`, and both answer the surviving count.
using ClipFn = unsigned NFS_STDCALL(void* planes, void* inPositions,
                                    void* inTexture, void* inColours,
                                    void* outPositions, void* outTexture,
                                    void* outColours);

// 0x006C0A30: reset the sub-object at node+0x10. thiscall, bare `ret`, no
// stack words.
using ResetFn = void* NFS_THISCALL(void* self);


}  // namespace

void NFS_THISCALL AppendClippedQuadFan_591460(
    void* self, float x0, float y0, float x1, float y1, float z, float u0,
    float v0, float u1, float v1, const unsigned* colours, void* target,
    void* trailing) {
    auto* const ferenderobject = static_cast<FERenderObject*>(self);
    if (target == nullptr) {
        ::nfs::CodeAt<AppendQuadFn>(0x00582660u)(
            self, x0, y0, x1, y1, z, u0, v0, u1, v1, colours, trailing);
        return;
    }

    float positions[kCeiling][4];
    float texture[kCeiling][2];
    float coloursIn[kCeiling][4];
    float coloursOut[kCeiling][4];
    float spare[kCeiling][4];
    unsigned packed[kCeiling * 2u];

    positions[0][0] = x0;
    positions[0][1] = y0;
    positions[0][2] = z;
    positions[1][0] = x1;
    positions[1][1] = y0;
    positions[1][2] = z;
    positions[2][0] = x1;
    positions[2][1] = y1;
    positions[2][2] = z;
    positions[3][0] = x0;
    positions[3][1] = y1;
    positions[3][2] = z;

    texture[0][0] = u0;
    texture[0][1] = v0;
    texture[1][0] = u1;
    texture[1][1] = v0;
    texture[2][0] = u1;
    texture[2][1] = v1;
    texture[3][0] = u0;
    texture[3][1] = v1;

    const unsigned char* const source =
        reinterpret_cast<const unsigned char*>(colours);
    for (unsigned corner = 0; corner < 4u; ++corner) {
        for (unsigned lane = 0; lane < 4u; ++lane) {
            volatile float slot =
                static_cast<long double>(
                    static_cast<int>(source[corner * 4u + lane])) *
                Global<const float>(NFS_LOCATION_ADDRESS(kByteToUnit));
            coloursIn[corner][lane] = slot;
        }
    }

    const auto transform = &::nfs::math::eMulVector3;
    const void* const matrix = static_cast<unsigned char*>(self) + 0x30;
    transform(positions[0], matrix, positions[0]);
    transform(positions[1], matrix, positions[1]);
    transform(positions[2], matrix, positions[2]);
    transform(positions[3], matrix, positions[3]);

    // Two branches and not one computed address: written as a choice of
    // literals, GCC folds the pair into arithmetic and 0x00582D20 stops
    // appearing in our code at all.
    unsigned count;
    if ((At<unsigned char>(target, 0x50) & 1u) != 0u) {
        count = ::nfs::CodeAt<ClipFn>(0x00584800u)(
            target, positions, texture, coloursIn, spare, packed, coloursOut);
    } else {
        count = ::nfs::CodeAt<ClipFn>(0x00582d20u)(
            target, positions, texture, coloursIn, spare, packed, coloursOut);
    }
    if (count == 0u) {
        return;
    }

    unsigned char* const folded = reinterpret_cast<unsigned char*>(packed);
    for (unsigned vertex = 0; vertex < count; ++vertex) {
        for (unsigned lane = 0; lane < 4u; ++lane) {
            const long double scaled =
                static_cast<long double>(coloursOut[vertex][lane]) *
                Global<const float>(NFS_LOCATION_ADDRESS(kUnitToByte));
            folded[vertex * 4u + lane] =
                static_cast<unsigned char>(::nfs::math::IntegerConversion::ToInt32(scaled));
        }
    }

    const unsigned limit = count - 2u;
    if (limit == 0u) {
        return;
    }

    void* const head = static_cast<unsigned char*>(self) + 0x18;
    unsigned index = 0;
    do {
        void* const taken = GeometrySlotPools::AllocatePolygon();

        if (taken != nullptr) {
            ::nfs::Named<ResetFn>(&::nfs::render::Reset_6c0a30)(
                static_cast<unsigned char*>(taken) + 0x10);
            At<unsigned>(taken, 0xb4) = 0u;
        }

        // Below the `je` at 0x005918C5 the original goes on through the
        // pointer whether or not it is null.
        void* const node = ::nfs::Opaque(taken);
        At<unsigned>(node, 0xb0) = 0u;

        void* const tail = ferenderobject->field_1c;
        At<void*>(tail, 0x0) = node;
        ferenderobject->field_1c = node;
        At<void*>(node, 0x4) = tail;
        At<void*>(node, 0x0) = head;
        At<int>(self, 0x20) = At<int>(self, 0x20) + 1;

        const unsigned second = index + 1u;
        const unsigned third = index + 2u;

        At<float>(node, 0x10) = positions[0][0];
        At<float>(node, 0x14) = positions[0][1];
        At<float>(node, 0x18) = positions[0][2];
        At<float>(node, 0x50) = texture[0][0];
        At<float>(node, 0x54) = texture[0][1];
        At<unsigned>(node, 0x90) = packed[0];

        At<float>(node, 0x20) = positions[second][0];
        At<float>(node, 0x24) = positions[second][1];
        At<float>(node, 0x28) = positions[second][2];
        At<float>(node, 0x58) = texture[second][0];
        At<float>(node, 0x5c) = texture[second][1];
        At<unsigned>(node, 0x94) = packed[second];

        At<float>(node, 0x30) = positions[third][0];
        At<float>(node, 0x34) = positions[third][1];
        At<float>(node, 0x38) = positions[third][2];
        At<float>(node, 0x60) = texture[third][0];
        At<float>(node, 0x64) = texture[third][1];
        At<unsigned>(node, 0x98) = packed[third];

        // The fourth corner repeats the third, which is how a triangle is
        // carried in a slot that holds a quad.
        At<float>(node, 0x40) = At<float>(node, 0x30);
        At<float>(node, 0x44) = At<float>(node, 0x34);
        At<float>(node, 0x48) = At<float>(node, 0x38);

        At<float>(node, 0x6c) = At<float>(node, 0x64);
        const float repeated = At<float>(node, 0x60);
        At<float>(node, 0x68) = repeated;
        At<unsigned>(node, 0x9c) = packed[third];
        At<float>(node, 0x70) = repeated;

        At<unsigned char>(node, 0xa1) = 1u;
        At<unsigned char>(node, 0xa0) = 1u;

        ++index;
    } while (index < limit);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591460, nfs::frontend::AppendClippedQuadFan_591460);
NFS_DIAGNOSTIC_CODE(0x00591460, nfs::frontend::AppendClippedQuadFan_591460);
