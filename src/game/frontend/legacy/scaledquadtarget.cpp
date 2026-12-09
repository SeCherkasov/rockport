#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/textures/textureinfoplatinterface.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AppendClippedQuadFan_591460(void* self, float x0, float y0, float x1, float y1, float z, float u0, float v0, float u1, float v1, const unsigned* colours, void* target, void* trailing);
void NFS_THISCALL PublishRows_582c70(void* self);
void* NFS_THISCALL Pick_517a00(void* self);
}  // namespace nfs::frontend
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// 0x0059A500 -- one arm of the drawing switch at 0x005A45B0.
//
// That switch dispatches on a widget's shape word ([widget+0x18]) through a
// jump table at 0x005A466C, and every arm has the same shape: `this` in ecx
// and three stack arguments, `ret 0xc`. The arms next to this one -- 0x0059A790,
// 0x005A4390, 0x00599DB0, 0x0059A060 -- take exactly the same three.
//
// This arm draws one textured quad. It does four things in order:
//
//   1. builds the object's transform. 0x005848B0 fills a 4x4 matrix and a
//      four-word colour array out of the widget's source record, and answers
//      a material handle (zero on its failure path). The matrix is then
//      multiplied by an identity whose translation row is (320, 240, 0) --
//      the screen centre -- so what comes out is in screen space. The identity
//      is spelled out word by word rather than filled in a loop: at -O3 a fill
//      loop becomes a memset, and the original makes no call there.
//
//   2. resolves the widget's texture. 0x00503400 is cdecl and takes the
//      widget's handle at +0x24 plus the constants 1 and 0. What it answers is
//      a texture record whose real, unpadded size lives in two signed 16-bit
//      fields at +0x44 and +0x46.
//
//   3. picks the batch to draw into. A caller that passed one (argument two)
//      gets it retargeted through 0x00591A00; a caller that passed null gets a
//      fresh one from 0x00591AB0, which takes the widget and the texture. Both
//      are thiscall, and the second answers the batch in eax.
//
//   4. emits the quad. The corners are the unit square around the origin --
//      (-0.5,-0.5) to (0.5,0.5) -- and the transform above places it. The
//      texture coordinates are the source record's four floats at +0x44..+0x50
//      scaled by the ratio between the texture's real size and its size rounded
//      up to a power of two: hardware of 2005 wanted power-of-two textures, and
//      the picture sits in the corner of the padded sheet.
//
// Two details of the original are reproduced literally rather than tidied.
//
// The size-to-float conversions are unsigned. The two fields are read with
// `movsx`, so a negative size stays negative as an integer, but the conversion
// that follows is MSVC's unsigned idiom -- `fild` then a conditional
// `fadd 4294967296.0` when the sign bit is set. A negative size therefore
// becomes a huge positive float, not a negative one, and the rounding below
// treats it the same way.
//
// The colour packing halves three of the four channels and not the fourth:
// the word that goes to all four corners is (a << 24) | ((r/2) << 16) |
// ((g/2) << 8) | (b/2), with each halving a signed division that rounds
// toward zero (`cdq; sub; sar 1`). Which channel is which is a guess from the
// order alone; the arithmetic is not.
//
// Nobody reads eax after this function: its only caller tail-returns, and that
// caller's caller does the same. It is void, as the body says.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The original's rounding, kept in its own shape. It is not quite "round up to
// a power of two": the loop starts at two, so an extent of one answers two,
// and an extent of zero answers zero rather than one. The shift that feeds the
// loop is logical, on the whole 32-bit register.
// The colour word the drawing arms hand to the emitter. Three channels are
// halved and the fourth is not: (a << 24) | ((r/2) << 16) | ((g/2) << 8) |
// (b/2). Each halving is a signed division that rounds toward zero, which is
// what `cdq; sub; sar 1` does; the shifts are on the raw bits, so a channel
// wider than a byte spills into its neighbour exactly as it does in the
// original. Which channel is which is a guess from the order alone.
unsigned PackCorner(const int* channels) {
    const unsigned red = static_cast<unsigned>(channels[0] / 2);
    const unsigned green = static_cast<unsigned>(channels[1] / 2);
    const unsigned blue = static_cast<unsigned>(channels[2] / 2);
    const unsigned alpha = static_cast<unsigned>(channels[3]);
    return ((((red | (alpha << 8)) << 8) | green) << 8) | blue;
}

unsigned RoundUpToPowerOfTwo(int extent) {
    if (extent == 0) {
        return 0u;
    }
    unsigned rest = static_cast<unsigned>(extent - 1) >> 1;
    unsigned size = 2u;
    while (rest != 0u) {
        rest >>= 1;
        size <<= 1;
    }
    return size;
}

}  // namespace

// 0x005848B0 -- fills the matrix and the four source colours out of the
// widget's record, answers a material handle. `ret 0x14`, five arguments on
// the stack and a sixth in ecx: it saves ecx to a local at 0x005848CD and uses
// it as a base at 0x00584DB1, `movzx edx,BYTE PTR [eax+ecx*1+0xB9]`, whenever
// the `kind` argument is not nought. All three originals here reach it with
// their own object in ecx. Thiscall says exactly that -- object in ecx, five
// arguments on the stack, callee pops them.
using BuildQuadMatrixFn = void* NFS_THISCALL(void* owner, void* source,
                                             float* matrix, int* colours,
                                             unsigned kind, float scale);

// 0x0045ECF0 -- destination = left * right, cdecl, three arguments. The
// original passes the same matrix as destination and as left.
using MultiplyFn = void(float* destination, const float* left,
                        const float* right);

// 0x00503400 -- cdecl, `ret`, three arguments; answers the texture record.
using ResolveTextureFn = void*(void* handle, int one, int zero);

// 0x00591AB0 -- thiscall, `ret 0x8`; answers a fresh batch in eax.
using OpenBatchFn = void* NFS_THISCALL(void* self, void* widget, void* texture);

// 0x00591A00 -- thiscall, `ret 0x4`.
using RetargetBatchFn = void NFS_THISCALL(void* batch, void* target);

// 0x00591460 -- thiscall, `ret 0x30`: twelve stack arguments.
using EmitQuadFn = void NFS_THISCALL(void* batch, float left, float top,
                                     float right, float bottom, float scale,
                                     float u0, float v0, float u1, float v1,
                                     const unsigned* colours, void* material,
                                     void* target);

// 0x00582C70 -- thiscall, bare `ret`, nothing on the stack.
using CloseBatchFn = void NFS_THISCALL(void* batch);

// 0x00517A00 -- thiscall, bare `ret`, nothing on the stack; answers the
// texture record. With the mode word already known to be five it answers the
// fixed record at 0x0091CB28 every time, but it is called all the same,
// because that is what the original does.
using GetTextureFn = void* NFS_THISCALL(void* context);

// 0x0056B010 -- thiscall, `ret 0x4`: seventy words copied out of `this` into
// the caller's buffer with `rep movsd`. It answers the buffer.
using SnapshotFn = void* NFS_THISCALL(void* context, unsigned* buffer);

void NFS_THISCALL EmitScaledQuad_59a500(void* self, void* widget, void* batch,
                                        void* target) {
    float screen[16];
    float matrix[16];
    int sourceColours[4];
    unsigned cornerColours[4];

    screen[0] = 1.0f;    screen[1] = 0.0f;    screen[2] = 0.0f;
    screen[3] = 0.0f;    screen[4] = 0.0f;    screen[5] = 1.0f;
    screen[6] = 0.0f;    screen[7] = 0.0f;    screen[8] = 0.0f;
    screen[9] = 0.0f;    screen[10] = 1.0f;   screen[11] = 0.0f;
    screen[12] = ::nfs::frontend::widescreen::HudHalfWidth(); screen[13] = 240.0f; screen[14] = 0.0f;
    screen[15] = 1.0f;

    void* const source = At<void*>(widget, 0x2c);
    const unsigned kind = At<unsigned short>(widget, 0x20);

    void* const material = ::nfs::CodeAt<BuildQuadMatrixFn>(0x005848b0u)(
        self, source, matrix, sourceColours, kind, 1.0f);
    ::nfs::CodeAt<MultiplyFn>(0x0045ecf0u)(matrix, screen, matrix);

    void* const texture = ::nfs::CodeAt<ResolveTextureFn>(0x00503400u)(
        At<void*>(widget, 0x24), 1, 0);

    void* run = batch;
    if (run == nullptr) {
        run = ::nfs::CodeAt<OpenBatchFn>(0x00591ab0u)(self, widget, texture);
    } else {
        ::nfs::CodeAt<RetargetBatchFn>(0x00591a00u)(run, target);
    }

    auto* const texture_info = static_cast<::nfs::render::TextureInfoPlatInterface*>(texture);
    const int width = texture_info->field_44;
    const int height = texture_info->field_46;
    const unsigned paddedWidth = RoundUpToPowerOfTwo(width);
    const unsigned paddedHeight = RoundUpToPowerOfTwo(height);

    // Unsigned on both sides of each division, exactly as the original.
    const float scaleX = static_cast<float>(static_cast<unsigned>(width)) /
                         static_cast<float>(paddedWidth);
    const float scaleY = static_cast<float>(static_cast<unsigned>(height)) /
                         static_cast<float>(paddedHeight);

    const unsigned packed = PackCorner(sourceColours);

    cornerColours[0] = packed;
    cornerColours[1] = packed;
    cornerColours[2] = packed;
    cornerColours[3] = packed;

    const float u0 = scaleX * At<float>(source, 0x44);
    const float v0 = scaleY * At<float>(source, 0x48);
    const float u1 = scaleX * At<float>(source, 0x4c);
    const float v1 = scaleY * At<float>(source, 0x50);

    // The screen-space transform goes into the batch as sixteen words. The
    // original does this with `rep movsd` in the middle of the four
    // multiplications above; all four reads of the source record happen before
    // it, so the order between them does not matter.
    __builtin_memcpy(static_cast<unsigned char*>(run) + 0x30, matrix, 0x40u);

    ::nfs::Named<EmitQuadFn>(&::nfs::frontend::AppendClippedQuadFan_591460)(run, -0.5f, -0.5f, 0.5f, 0.5f, 1.0f,
                                           u0, v0, u1, v1, cornerColours,
                                           material, target);

    At<void*>(run, 0x14) = texture;
    ::nfs::Named<CloseBatchFn>(&::nfs::frontend::PublishRows_582c70)(run);
}

// ---------------------------------------------------------------------------
// 0x00599DB0 -- the arm next door, and the same four steps in the same order.
// Three things differ.
//
// It draws only while the object behind the global at 0x0091CB10 is in mode
// five: a null pointer or any other mode and the function returns having done
// nothing. The texture is that object's own, taken through 0x00517A00 rather
// than resolved from the widget, and 0x00517A00 re-tests the very mode this
// function has just tested -- so with mode five it always answers the fixed
// record at 0x0091CB28.
//
// The quad covers the whole texture rather than a rectangle inside it: u runs
// 0..scaleX, v runs 0..scaleY, and the sixth argument to the emitter, which
// the neighbour spends on a left texture edge, is a literal zero here.
//
// The v pair is the one thing that is decided rather than computed. The global
// object is snapshotted -- seventy words, 0x118 bytes, copied onto the stack by
// 0x0056B010 -- and the word at +0x0C of the copy picks which way up the
// texture goes: zero flips it (v from scaleY down to zero), anything else
// leaves it (v from zero up to scaleY). A render target that the hardware
// filled upside down is the obvious reason, but the disassembler only shows
// the choice, not the reason for it.
// ---------------------------------------------------------------------------

void NFS_THISCALL EmitTargetQuad_599db0(void* self, void* widget, void* batch,
                                        void* target) {
    void* const context = *reinterpret_cast<::nfs::video::MoviePlayer* const*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (context == nullptr) {
        return;
    }
    if (At<int>(context, 0x11c) != 5) {
        return;
    }

    void* const texture = ::nfs::Named<GetTextureFn>(&::nfs::frontend::Pick_517a00)(context);

    float screen[16];
    float matrix[16];
    int sourceColours[4];
    unsigned cornerColours[4];
    unsigned snapshot[70];

    screen[0] = 1.0f;    screen[1] = 0.0f;    screen[2] = 0.0f;
    screen[3] = 0.0f;    screen[4] = 0.0f;    screen[5] = 1.0f;
    screen[6] = 0.0f;    screen[7] = 0.0f;    screen[8] = 0.0f;
    screen[9] = 0.0f;    screen[10] = 1.0f;   screen[11] = 0.0f;
    screen[12] = ::nfs::frontend::widescreen::HudHalfWidth(); screen[13] = 240.0f; screen[14] = 0.0f;
    screen[15] = 1.0f;

    void* const source = At<void*>(widget, 0x2c);
    const unsigned kind = At<unsigned short>(widget, 0x20);

    void* const material = ::nfs::CodeAt<BuildQuadMatrixFn>(0x005848b0u)(
        self, source, matrix, sourceColours, kind, 1.0f);
    ::nfs::CodeAt<MultiplyFn>(0x0045ecf0u)(matrix, screen, matrix);

    void* run = batch;
    if (run == nullptr) {
        run = ::nfs::CodeAt<OpenBatchFn>(0x00591ab0u)(self, widget, texture);
    } else {
        ::nfs::CodeAt<RetargetBatchFn>(0x00591a00u)(run, target);
    }

    const unsigned packed = PackCorner(sourceColours);

    cornerColours[0] = packed;
    cornerColours[1] = packed;
    cornerColours[2] = packed;
    cornerColours[3] = packed;

    auto* const texture_info = static_cast<::nfs::render::TextureInfoPlatInterface*>(texture);
    const int width = texture_info->field_44;
    const int height = texture_info->field_46;
    const unsigned paddedWidth = RoundUpToPowerOfTwo(width);
    const unsigned paddedHeight = RoundUpToPowerOfTwo(height);

    const float scaleX = static_cast<float>(static_cast<unsigned>(width)) /
                         static_cast<float>(paddedWidth);
    const float scaleY = static_cast<float>(static_cast<unsigned>(height)) /
                         static_cast<float>(paddedHeight);

    // The global is read a second time here, not carried over from the guard
    // above: the original loads ds:0x0091CB10 again.
    void* const copy = ::nfs::CodeAt<SnapshotFn>(0x0056b010u)(
        *reinterpret_cast<::nfs::video::MoviePlayer* const*>(NFS_ADDR(::nfs::video::MoviePlayback().player)), snapshot);

    float topV = 0.0f;
    float bottomV = 0.0f;
    if (At<unsigned>(copy, 0xc) == 0u) {
        topV = scaleY;
        bottomV = 0.0f;
    } else {
        topV = 0.0f;
        bottomV = scaleY;
    }

    __builtin_memcpy(static_cast<unsigned char*>(run) + 0x30, matrix, 0x40u);

    // FMVWidescreenMode=1: expand both axes of the movie quad (0x0059A02A).
    constexpr float extent = 0.5f / ((4.0f / 3.0f) / (16.0f / 9.0f));
    ::nfs::Named<EmitQuadFn>(&::nfs::frontend::AppendClippedQuadFan_591460)(run, -extent, -extent, extent, extent, 1.0f,
                                           0.0f, topV, scaleX, bottomV,
                                           cornerColours, material, target);

    At<void*>(run, 0x14) = texture;
    ::nfs::Named<CloseBatchFn>(&::nfs::frontend::PublishRows_582c70)(run);
}

// ---------------------------------------------------------------------------
// 0x0059A790 -- the third arm, and the one that colours the corners
// separately. Everything else is 0x0059A500 word for word: the same screen
// transform, the same texture lookup through 0x00503400, the same choice
// between opening a batch and retargeting one, the same unit square, and the
// same four texture coordinates scaled by real-size-over-padded-size.
//
// What differs is where the colours come from. The neighbour takes the four
// words 0x005848B0 writes and packs one colour out of them for all four
// corners. This one ignores that buffer entirely -- it is still filled,
// because 0x005848B0 fills it, and it is still passed, because there is
// nowhere else for it to go -- and reads four separate groups of four channels
// straight out of the widget's source record at +0x54, +0x64, +0x74 and +0x84.
// One packed word per corner, sixteen bytes of the record apiece.
//
// That the four groups are sixteen bytes apart and read in the same channel
// order is the whole evidence for calling the field a colour[4][4]; nothing
// names it.
// ---------------------------------------------------------------------------

void NFS_THISCALL EmitCornerColouredQuad_59a790(void* self, void* widget,
                                                void* batch, void* target) {
    float screen[16];
    float matrix[16];
    int filledColours[4];
    unsigned cornerColours[4];

    screen[0] = 1.0f;    screen[1] = 0.0f;    screen[2] = 0.0f;
    screen[3] = 0.0f;    screen[4] = 0.0f;    screen[5] = 1.0f;
    screen[6] = 0.0f;    screen[7] = 0.0f;    screen[8] = 0.0f;
    screen[9] = 0.0f;    screen[10] = 1.0f;   screen[11] = 0.0f;
    screen[12] = ::nfs::frontend::widescreen::HudHalfWidth(); screen[13] = 240.0f; screen[14] = 0.0f;
    screen[15] = 1.0f;

    void* const source = At<void*>(widget, 0x2c);
    const unsigned kind = At<unsigned short>(widget, 0x20);

    void* const material = ::nfs::CodeAt<BuildQuadMatrixFn>(0x005848b0u)(
        self, source, matrix, filledColours, kind, 1.0f);
    ::nfs::CodeAt<MultiplyFn>(0x0045ecf0u)(matrix, screen, matrix);

    void* const texture = ::nfs::CodeAt<ResolveTextureFn>(0x00503400u)(
        At<void*>(widget, 0x24), 1, 0);

    void* run = batch;
    if (run == nullptr) {
        run = ::nfs::CodeAt<OpenBatchFn>(0x00591ab0u)(self, widget, texture);
    } else {
        ::nfs::CodeAt<RetargetBatchFn>(0x00591a00u)(run, target);
    }

    auto* const texture_info = static_cast<::nfs::render::TextureInfoPlatInterface*>(texture);
    const int width = texture_info->field_44;
    const int height = texture_info->field_46;
    const unsigned paddedWidth = RoundUpToPowerOfTwo(width);
    const unsigned paddedHeight = RoundUpToPowerOfTwo(height);

    const float scaleX = static_cast<float>(static_cast<unsigned>(width)) /
                         static_cast<float>(paddedWidth);
    const float scaleY = static_cast<float>(static_cast<unsigned>(height)) /
                         static_cast<float>(paddedHeight);

    for (unsigned corner = 0; corner < 4u; ++corner) {
        cornerColours[corner] = PackCorner(reinterpret_cast<const int*>(
            static_cast<unsigned char*>(source) + 0x54u + corner * 0x10u));
    }

    const float u0 = scaleX * At<float>(source, 0x44);
    const float v0 = scaleY * At<float>(source, 0x48);
    const float u1 = scaleX * At<float>(source, 0x4c);
    const float v1 = scaleY * At<float>(source, 0x50);

    __builtin_memcpy(static_cast<unsigned char*>(run) + 0x30, matrix, 0x40u);

    ::nfs::Named<EmitQuadFn>(&::nfs::frontend::AppendClippedQuadFan_591460)(run, -0.5f, -0.5f, 0.5f, 0.5f, 1.0f,
                                           u0, v0, u1, v1, cornerColours,
                                           material, target);

    At<void*>(run, 0x14) = texture;
    ::nfs::Named<CloseBatchFn>(&::nfs::frontend::PublishRows_582c70)(run);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059a500, nfs::frontend::EmitScaledQuad_59a500);
NFS_DIAGNOSTIC_CODE(0x0059a500, nfs::frontend::EmitScaledQuad_59a500);
NFS_BIND_CODE(0x00599db0, nfs::frontend::EmitTargetQuad_599db0);
NFS_DIAGNOSTIC_CODE(0x00599db0, nfs::frontend::EmitTargetQuad_599db0);
NFS_BIND_CODE(0x0059a790, nfs::frontend::EmitCornerColouredQuad_59a790);
NFS_DIAGNOSTIC_CODE(0x0059a790, nfs::frontend::EmitCornerColouredQuad_59a790);
