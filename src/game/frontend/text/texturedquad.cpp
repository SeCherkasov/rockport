#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widescreen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL AppendQuadCornerUv_582870(void* self, unsigned left, unsigned top, unsigned right, unsigned bottom, unsigned depth, unsigned u0, unsigned v0, unsigned u1, unsigned v1, unsigned secondU0, unsigned secondV0, unsigned secondU1, unsigned secondV1, unsigned secondU2, unsigned secondV2, unsigned secondU3, unsigned secondV3, const unsigned* colours, void* firstTail, void* secondTail);
void NFS_THISCALL DrainList_591a00(void* self, unsigned unused);
void NFS_THISCALL PublishRows_582c70(void* self);
void* NFS_THISCALL Allocate_591ab0(void* /*self*/, void* owner, void* argument);
}  // namespace nfs::frontend
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// 0x0059A060, 1177 bytes, thiscall over three stack words: `mov ebx,ecx` at
// 0x0059A07E and `ret 0xC` at 0x0059A4F6. One caller, 0x005A45B0.
//
// The frame is aligned -- `and esp,0xfffffff0; sub esp,0xf4` -- so the
// arguments are named through ebp ([ebp+0x8], [ebp+0xC], [ebp+0x10]) and every
// local through esp. Below, F is esp after the three register pushes; the
// frame runs F+0xC..F+0x100 and the locals are quoted by that name.
//
// What the body does is emit one textured quad for a front end element.
//
// First it composes the basis. A translation matrix is written word by word
// into F+0x80 -- identity with 320.0 and 240.0 in its last row
// (0x0059A091..0x0059A136) -- while 0x005848B0 is handed the element's shape
// at +0x2C, two output buffers (F+0xC0 for a matrix, F+0x60 for four words),
// the count at the element's +0x20 taken as an unsigned short, and the word
// 0x3F800000. 0x005848B0 is thiscall and keeps `this` at once (`mov
// [esp+0x1c],ecx`), and its `ret 0x14` proves the five stack words. Then
// 0x0045ECF0 -- the five-byte relay onto 0x006BD900 -- multiplies the
// translation into that matrix in place (0x0059A159, destination and second
// source the same address, which is the original's own aliasing).
//
// Next it asks for two records: 0x00503400 over the element's +0x24, and
// 0x00503400 over slot 0 of the element, which 0x005B35A0 answers. 0x005B35A0
// is thiscall with one stack word (`ret 0x4`) and answers [ecx+index*4+0x60]
// for an index below three, which is why the three pushes at
// 0x0059A16E..0x0059A172 serve two calls at once: the top word is 0x005B35A0's
// index and the two below it are the second and third words of the second
// 0x00503400. The first record lands in F+0x44 and the second in F+0x50.
//
// Then the second argument is either filled in or drained: null goes to
// 0x00591AB0, which is stdcall and answers the new object (the `mov ecx,ebx`
// at 0x0059A199 in front of it is dead -- 0x00591AB0 opens on ds:0x91CF9C and
// never reads ecx), and non-null goes to 0x00591A00 with the third argument.
// The answer is written back over the second argument's own frame slot
// (0x0059A1A0) and read out of it again at 0x0059A405.
//
// The two sizes come out of the first record as signed shorts at +0x44 and
// +0x46 (0x0059A1B2, 0x0059A1B8) and are then converted as *unsigned*: every
// `fild` here is followed by `test r,r; jge` and a conditional `fadd
// ds:0x891214`, which is MSVC's unsigned-to-float. Each size is also rounded
// up to a power of two by the `(n-1)>>1` loop at 0x0059A1E6 and 0x0059A206 --
// two is its floor and zero its answer for zero -- and the ratio of the size
// to that power is what scales the texture coordinates.
//
// The ratio is computed twice, and the two are not the same computation. Both
// times the width stays on the register stack at full width (`fild`, `fadd`,
// then `fdivp`) while the height goes out to memory as a float first -- `fstp
// [esp+0x10]` at 0x0059A1E0 and 0x0059A2D6, `fdivr [esp+0x10]` at 0x0059A24A,
// `fdivr [esp+0x40]` at 0x0059A346 over the word copy made at 0x0059A2DE. So
// the width is divided wide and the height is divided rounded, and that is
// reproduced here rather than tidied up.
//
// The first stage's four coordinates are the ratios times the shape's +0x44,
// +0x48, +0x4C and +0x50, each `fstp` and so each rounded once
// (0x0059A295..0x0059A2AE). The second stage's are the ratios times +0x54,
// +0x58, +0x6C and +0x70, rounded the same way (0x0059A352..0x0059A36B), and
// then multiplied by the rounded size (0x0059A36F..0x0059A3AF) into eight
// slots at F+0x20 laid out as the corners (left,top) (right,top)
// (right,bottom) (left,bottom) -- each of the four values is put down twice,
// once by `fst` and once by `fstp`, which is the same rounded word both times.
//
// Those eight go to 0x0056FAE0, which turns them about their own middle. It
// takes the array in esi (`lea esi,[esp+0x2c]` at 0x0059A3ED) and three floats
// on the stack, so the call goes through NFS_PASS_ESI_CDECL_R; its three
// arguments are the shape's +0x8C scaled by ds:0x89551C, and the two sizes
// scaled by the shape's +0x84 and +0x88 less half of themselves -- `half`
// being ds:0x8933D4 (0x0059A3B3..0x0059A3F7).
//
// After the turn every coordinate is scaled by ds:0x89096C over its own size:
// the two reciprocals are held wide on the register stack and each of the
// eight products is rounded once as it goes down (0x0059A40F..0x0059A463).
//
// Last the composed matrix is copied into the second argument's +0x30 with
// `rep movs DWORD` over sixteen words (0x0059A47F, so the word form of
// CopyWords and not the block one), and everything is handed to 0x00582870 --
// the twenty-word quad emitter of frontend/epolyquads.cpp -- with the corners
// at -0.5, -0.5, 0.5, 0.5, depth 1.0, the first stage as a rectangle, the
// second stage as the four turned pairs, a colour array of four equal words
// and the two records as the two tails.
//
// That colour is packed out of the four words 0x005848B0 left at F+0x60
// (0x0059A246..0x0059A278): the fourth word takes the top byte and the first
// three are halved with the signed `cdq; sub; sar 1` idiom and packed below
// it, each `or` over the whole register.
//
// Then the first record is stored at the object's +0x14 -- esi still holds it
// across the call, 0x00582870 being thiscall and esi callee-saved -- and
// 0x00582C70 publishes the rows. Nothing is returned: what the original leaves
// in eax is whatever 0x00582C70 left there, and 0x00582C70 has no answer.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Every `fst`/`fstp` of the original in the middle of an expression. The type
// alone does not round: a product of two floats stays on the register stack at
// -O3, and only a volatile slot puts it down.
inline __attribute__((always_inline)) float Rounded(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The words the original pushes are words: it never puts a coordinate through
// the coprocessor on its way to 0x00582870, and neither do we.
inline __attribute__((always_inline)) unsigned WordOf(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

// 0x0059A1E6 and its three copies: the smallest power of two that reaches
// `value`, with two as the floor and zero for zero.
inline unsigned RoundUpToPower(unsigned value) {
    if (value == 0u) {
        return 0u;
    }
    unsigned rest = (value - 1u) >> 1;
    unsigned power = 2u;
    while (rest != 0u) {
        rest >>= 1;
        power <<= 1;
    }
    return power;
}

// 0x005848B0: thiscall, `ret 0x14`. Fills a sixteen-word matrix and four words
// from the shape. Still the game's own.
using ComposeFn = void NFS_THISCALL(void* self, void* shape, void* matrix,
                                    void* words, unsigned count,
                                    unsigned scale);

// 0x0045ECF0: `jmp 0x006BD900`, cdecl, three words -- destination first.
// Replaced by nfs::sweep06::Shuffle_45ecf0, hence CodeAt.
using MultiplyFn = void(void* destination, const void* first,
                        const void* second);

// 0x00503400: cdecl, three words, bare `ret`; answers a record. Still the
// game's own.
using RecordFn = void*(void* key, int first, int second);

// 0x005B35A0: thiscall, `ret 0x4`; slot `index` of the element, or -1 past
// three. Still the game's own.
using SlotFn = void* NFS_THISCALL(void* self, unsigned index);

// 0x00591AB0: stdcall, `ret 0x8`. Replaced by
// nfs::frontend::Allocate_591ab0, hence CodeAt.
using AllocateFn = void* NFS_THISCALL (void* /*self*/, void* owner, void* argument);

// 0x00591A00: thiscall, `ret 0x4`. Replaced by
// nfs::frontend::DrainList_591a00, hence CodeAt.
using DrainFn = void NFS_THISCALL(void* self, unsigned argument);

// 0x0056FAE0: the corner array in esi, three floats on the stack. The register
// argument goes last, which is what the macro's fetch offsets are written for.
NFS_PASS_ESI_CDECL_R(3, void, RotateCorners_56fae0,
                     (float /*turn*/, float /*shiftFirst*/,
                      float /*shiftSecond*/, void* /*corners*/), 0x0056fae0u)

// 0x00582870: thiscall, `ret 0x50`. Replaced by
// nfs::frontend::AppendQuadCornerUv_582870, hence CodeAt.
using AppendFn = unsigned NFS_THISCALL(
    void* self, unsigned left, unsigned top, unsigned right, unsigned bottom,
    unsigned depth, unsigned u0, unsigned v0, unsigned u1, unsigned v1,
    unsigned secondU0, unsigned secondV0, unsigned secondU1,
    unsigned secondV1, unsigned secondU2, unsigned secondV2,
    unsigned secondU3, unsigned secondV3, const unsigned* colours,
    void* firstTail, void* secondTail);

// 0x00582C70: thiscall, no stack words. Replaced by
// nfs::frontend::PublishRows_582c70, hence CodeAt.
using PublishFn = void NFS_THISCALL(void* self);

constexpr auto kHalfCell = NFS_DATA_LOCATION(sharedGeneralHalf);   // 0.5f
constexpr auto kTurnScale = NFS_DATA_LOCATION(degreeConversionAndChannel);
constexpr auto kSpan = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);

}  // namespace

void NFS_THISCALL BuildTexturedQuad_59a060(void* self, void* element,
                                           void* holder, unsigned drain) {
    void* const shape = At<void*>(element, 0x2c);

    // F+0x80: identity with 320.0 and 240.0 in the last row, written a word at
    // a time exactly as the original writes it.
    unsigned translation[16];
    translation[0] = 0x3f800000u;
    translation[1] = 0u;
    translation[2] = 0u;
    translation[3] = 0u;
    translation[4] = 0u;
    translation[5] = 0x3f800000u;
    translation[6] = 0u;
    translation[7] = 0u;
    translation[8] = 0u;
    translation[9] = 0u;
    translation[10] = 0x3f800000u;
    translation[11] = 0u;
    translation[15] = 0x3f800000u;
    translation[12] = __builtin_bit_cast(unsigned, ::nfs::frontend::widescreen::HudHalfWidth());
    translation[13] = 0x43700000u;
    translation[14] = 0u;

    // F+0xC0 and F+0x60. Both are sized by the original's own frame: the
    // matrix reaches the top of it and the four words stop where the colours
    // begin.
    unsigned placed[16];
    int measured[4];

    ::nfs::CodeAt<ComposeFn>(0x005848b0u)(
        self, shape, placed, measured,
        Read<unsigned short>(element, 0x20), 0x3f800000u);

    ::nfs::CodeAt<MultiplyFn>(0x0045ecf0u)(placed, translation, placed);

    void* const first = ::nfs::CodeAt<RecordFn>(0x00503400u)(
        At<void*>(element, 0x24), 1, 0);
    void* const second = ::nfs::CodeAt<RecordFn>(0x00503400u)(
        ::nfs::CodeAt<SlotFn>(0x005b35a0u)(element, 0u), 1, 0);

    if (holder == nullptr) {
        holder = ::nfs::Named<AllocateFn>(&::nfs::frontend::Allocate_591ab0)(nullptr, element, first);
    } else {
        ::nfs::Named<DrainFn>(&::nfs::frontend::DrainList_591a00)(holder, drain);
    }

    const int wide = Read<short>(first, 0x44);
    const int high = Read<short>(first, 0x46);

    const unsigned widePower = RoundUpToPower(static_cast<unsigned>(wide));
    const unsigned highPower = RoundUpToPower(static_cast<unsigned>(high));

    // The width stays wide, the height goes down as a float first.
    const long double wideValue = static_cast<unsigned>(wide);
    const float highRounded = Rounded(static_cast<unsigned>(high));

    const long double wideRatio =
        wideValue / static_cast<long double>(widePower);
    const long double highRatio =
        static_cast<long double>(highRounded) /
        static_cast<long double>(highPower);

    const float firstU0 = Rounded(wideRatio * Read<float>(shape, 0x44));
    const float firstU1 = Rounded(wideRatio * Read<float>(shape, 0x4c));
    const float firstV0 = Rounded(highRatio * Read<float>(shape, 0x48));
    const float firstV1 = Rounded(highRatio * Read<float>(shape, 0x50));

    const unsigned colour =
        ((static_cast<unsigned>(measured[3]) << 8) |
         static_cast<unsigned>(measured[0] / 2));
    const unsigned packed =
        ((((colour << 8) | static_cast<unsigned>(measured[1] / 2)) << 8) |
         static_cast<unsigned>(measured[2] / 2));

    const unsigned colours[4] = {packed, packed, packed, packed};

    // The same two ratios again, and the width is wide here too. The `fst` at
    // 0x0059A2C0 is the only place the width is rounded, and that rounded word
    // is what the corners below are measured in.
    const float wideRounded = Rounded(wideValue);
    const float highRoundedAgain = Rounded(static_cast<unsigned>(high));

    const long double wideRatioAgain =
        wideValue / static_cast<long double>(widePower);
    const long double highRatioAgain =
        static_cast<long double>(highRoundedAgain) /
        static_cast<long double>(highPower);

    const float acrossNear = Rounded(wideRatioAgain * Read<float>(shape, 0x54));
    const float acrossFar = Rounded(wideRatioAgain * Read<float>(shape, 0x6c));
    const float downNear = Rounded(highRatioAgain * Read<float>(shape, 0x58));
    const float downFar = Rounded(highRatioAgain * Read<float>(shape, 0x70));

    const float left =
        Rounded(static_cast<long double>(wideRounded) * acrossNear);
    const float top =
        Rounded(static_cast<long double>(highRoundedAgain) * downNear);
    const float right =
        Rounded(static_cast<long double>(wideRounded) * acrossFar);
    const float bottom =
        Rounded(static_cast<long double>(highRoundedAgain) * downFar);

    float corners[8];
    corners[0] = left;
    corners[1] = top;
    corners[2] = right;
    corners[3] = top;
    corners[4] = right;
    corners[5] = bottom;
    corners[6] = left;
    corners[7] = bottom;

    const float half = Global<float>(NFS_LOCATION_ADDRESS(kHalfCell));
    RotateCorners_56fae0(
        Rounded(static_cast<long double>(Read<float>(shape, 0x8c)) *
                Global<float>(NFS_LOCATION_ADDRESS(kTurnScale))),
        Rounded(static_cast<long double>(wideRounded) * Read<float>(shape, 0x84) -
                static_cast<long double>(wideRounded) * half),
        Rounded(static_cast<long double>(highRoundedAgain) *
                    Read<float>(shape, 0x88) -
                static_cast<long double>(highRoundedAgain) * half),
        corners);

    const long double acrossScale =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kSpan))) / wideRounded;
    const long double downScale =
        static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kSpan))) / highRoundedAgain;

    corners[0] = Rounded(corners[0] * acrossScale);
    corners[1] = Rounded(corners[1] * downScale);
    corners[2] = Rounded(corners[2] * acrossScale);
    corners[3] = Rounded(corners[3] * downScale);
    corners[4] = Rounded(corners[4] * acrossScale);
    corners[5] = Rounded(corners[5] * downScale);
    corners[6] = Rounded(corners[6] * acrossScale);
    corners[7] = Rounded(corners[7] * downScale);

    ::nfs::CopyWords(static_cast<unsigned char*>(holder) + 0x30, placed, 0x10u);

    ::nfs::Named<AppendFn>(&::nfs::frontend::AppendQuadCornerUv_582870)(
        holder, 0xbf000000u, 0xbf000000u, 0x3f000000u, 0x3f000000u, 0x3f800000u,
        WordOf(firstU0), WordOf(firstV0), WordOf(firstU1), WordOf(firstV1),
        WordOf(corners[0]), WordOf(corners[1]), WordOf(corners[2]),
        WordOf(corners[3]), WordOf(corners[4]), WordOf(corners[5]),
        WordOf(corners[6]), WordOf(corners[7]), colours, first, second);

    At<void*>(holder, 0x14) = first;
    ::nfs::Named<PublishFn>(&::nfs::frontend::PublishRows_582c70)(holder);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059a060, nfs::frontend::BuildTexturedQuad_59a060);
NFS_DIAGNOSTIC_CODE(0x0059a060, nfs::frontend::BuildTexturedQuad_59a060);
