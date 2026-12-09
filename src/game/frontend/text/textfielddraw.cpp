#include "game/text/game_language.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool Lookup_57e920(short* destination, int room, unsigned key);
void NFS_THISCALL DrainList_591a00(void* self, unsigned unused);
void NFS_THISCALL EmitGlyphs_59ac60(void* font, void* vector, const unsigned short* text, void* record, void* transform, void* run, void* word);
void* FindKeyed_585b50(unsigned key);
void* NFS_THISCALL Allocate_591ab0(void* /*self*/, void* owner, void* argument);
}  // namespace nfs::frontend
namespace nfs::math {
void* Identity_4450c0(void* matrix);
}  // namespace nfs::math
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);
}  // namespace nfs::sweep06
namespace nfs::sweep22 {
}  // namespace nfs::sweep22



// 0x005A4390, 543 bytes, thiscall, `ret 0xC` -- `this` in ecx and three stack
// words. The one caller is 0x005A45B0.
//
// It lays one text field out: finds the font its record names, picks the text,
// builds the transform, squeezes the text horizontally if it is too wide for
// the field, and hands the lot to 0x0059AC60.
//
// The frame is one block on purpose. The original aligns esp to sixteen and
// opens 0x8E4 bytes, and the five things it keeps there stand back to back:
// a 0x40-byte matrix, then sixteen bytes, then a second 0x40-byte matrix, a
// third, and a 0x800-byte character buffer that ends exactly at the top of the
// frame. Two of those matrices are written by 0x006BD900 -- D3DXMatrixMultiply
// out of d3dx9_26.dll, reached through the argument-swapping relay at
// 0x0045ECF0 -- and one by 0x004450C0, and all three write sixty-four bytes.
// Declaring them as separate locals would let GCC lay them out in any order,
// and the sixteen-byte one has no size of its own: it is sixteen bytes because
// that is the gap the original left between the first matrix and the second.
// Keeping the whole frame as one array keeps every one of those distances.
// The alignment is not decoration either: the original's frame arithmetic puts
// each of the five on a sixteen-byte boundary, and D3DX reads matrices wide.
//
// What it does, in order:
//
//   * 0x00585B50 finds the font record for the key at record+0x24; a missing
//     record, or one with nothing at +0x08, ends the function;
//   * the second argument is either used as it stands -- and then 0x00591A00
//     is told about it, with the second argument as its own `this` and the
//     third as its word -- or, when it is null, made by 0x00591AB0 out of the
//     record and the font. Note that 0x00591AB0 is stdcall and does not read
//     ecx, which is why the `mov ecx,edi` in front of it costs nothing;
//   * the scale is 1.0 unless 0x008F41C0 says 8 or 9 and the record's key is
//     0x9583AA1A, and then it is 2.0. Both are written as the words they are:
//     the original moves them with `mov` and never lets them near the
//     coprocessor;
//   * the text is the record's own at +0x64, unless bit 1 of +0x1C is clear
//     and 0x0057E920 finds the string that the hash at +0x60 names, in which
//     case it is the buffer that call filled;
//   * the first matrix is an identity with (320, 240, 0) in its last row.
//     0x005848B0 builds the second matrix and the sixteen bytes out of the
//     record, and then the two matrices are multiplied together;
//   * the limit at record+0x74 is an *unsigned* word: the `fild` at 0x005A44FA
//     stands under a `jge` that adds 2^32 for the negative half, which is the
//     unsigned conversion MSVC emits. A limit of zero means no limit, and the
//     original says so by putting FLT_MAX in the slot. The test that decides
//     it is `test ah,0x44` with `jp`, which leaves "equal" alone on its branch
//     -- so the substitution happens exactly when the limit is zero;
//   * 0x00586130 measures the run. When there is a limit, the run is wider
//     than it, and bit 4 of record+0x6C is clear, a third matrix is made an
//     identity and its first cell is set to limit/measured -- a horizontal
//     squeeze, and only horizontal -- and the second matrix is multiplied by
//     it. The comparison there is `test ah,0x41` with `jne`, which skips
//     unless the run is strictly wider;
//   * everything goes to 0x0059AC60.
//
// The division is written through the coprocessor's own width and rounded once
// at the store, because that is what `fld m32; fdiv m32; fstp m32` does: the
// quotient is formed at the register's width and narrowed on the way to
// memory. The same holds for the limit, which is why it goes through a
// `volatile float` slot before anything compares against it.
//
// It answers nothing that can be read: the two early exits leave eax holding
// a null the original never meant as an answer, and the long path leaves
// whatever 0x0059AC60 left.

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

// 0x00585B50: the font record a key names. cdecl, one word. Replaced by
// nfs::frontend::FindKeyed_585b50, hence CodeAt.
using FindKeyedFn = void*(unsigned key);

// 0x00591AB0: make the layout object. stdcall, two words, `ret 0x8`.
// Replaced by nfs::frontend::Allocate_591ab0, hence CodeAt.
using AllocateFn = void* NFS_THISCALL (void* /*self*/, void* owner, void* argument);

// 0x00591A00: empty an existing one. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::DrainList_591a00, hence CodeAt.
using DrainFn = void NFS_THISCALL(void* self, unsigned word);

// 0x0057E920: the string a hash names, widened into the buffer. cdecl, three
// words. Replaced by nfs::frontend::Lookup_57e920, hence CodeAt.
using LookupFn = bool(short* destination, int room, unsigned key);

// 0x005848B0: builds the transform out of the record. thiscall, `ret 0x14`.
using BuildFn = void NFS_THISCALL(void* self, unsigned first, void* matrix,
                                  void* vector, unsigned flags,
                                  unsigned scale);

// 0x0045ECF0: `Shuffle(a, b, c)` -- pushes them back as (a, c, b) and tails
// into 0x006BD900, D3DXMatrixMultiply. cdecl, three words. Replaced by
// nfs::sweep06::Shuffle_45ecf0, hence CodeAt.
using MultiplyFn = void(void* out, void* first, void* second);

// 0x00586130: how wide the run is. thiscall, `ret 0x10`. Replaced by
// nfs::sweep22::MeasureRun_586130, hence CodeAt.
using MeasureFn = float NFS_THISCALL(void* font, const unsigned short* text,
                                     unsigned style, unsigned limit,
                                     unsigned char cut);

// 0x004450C0: a 4x4 identity. cdecl, one word. Replaced by
// nfs::math::Identity_4450c0, hence CodeAt.
using IdentityFn = void*(void* matrix);

// 0x0059AC60: the rest of the work. thiscall, `ret 0x18` -- six words.
using EmitFn = void NFS_THISCALL(void* font, void* vector,
                                 const unsigned short* text, void* record,
                                 void* matrix, void* second, void* third);

}  // namespace

void NFS_THISCALL DrawTextField_5a4390(void* self, void* record, void* second,
                                       void* third) {
    void* const font =
        ::nfs::Named<FindKeyedFn>(&::nfs::frontend::FindKeyed_585b50)(At<unsigned>(record, 0x24));
    if (font == nullptr) {
        return;
    }
    void* const glyphs = At<void*>(font, 0x08);
    if (glyphs == nullptr) {
        return;
    }

    if (second == nullptr) {
        second = ::nfs::Named<AllocateFn>(&::nfs::frontend::Allocate_591ab0)(nullptr, record, glyphs);
    } else {
        ::nfs::Named<DrainFn>(&::nfs::frontend::DrainList_591a00)(second,
                                            reinterpret_cast<unsigned>(third));
    }

    unsigned scale = 0x3f800000u;
    const unsigned mode = ::nfs::text::GameLanguage::Current();
    if ((mode == 8u || mode == 9u) &&
        At<unsigned>(record, 0x24) == 0x9583aa1au) {
        scale = 0x40000000u;
    }

    // One block, laid out the way the original's frame is. See the note above.
    alignas(16) unsigned char frame[0x8d0];
    unsigned char* const matrix = frame + 0x000;   // the identity + translate
    unsigned char* const vector = frame + 0x040;   // sixteen bytes
    unsigned char* const placed = frame + 0x050;   // what the two build
    unsigned char* const squeeze = frame + 0x090;  // the horizontal squeeze
    unsigned char* const buffer = frame + 0x0d0;   // 0x800 bytes of text

    const unsigned short* text;
    if ((At<unsigned char>(record, 0x1c) & 0x02u) == 0u &&
        ::nfs::Named<LookupFn>(&::nfs::frontend::Lookup_57e920)(
            reinterpret_cast<short*>(buffer), 0x800,
            At<unsigned>(record, 0x60))) {
        text = reinterpret_cast<const unsigned short*>(buffer);
    } else {
        text = At<const unsigned short*>(record, 0x64);
    }

    At<unsigned>(matrix, 0x00) = 0x3f800000u;
    At<unsigned>(matrix, 0x04) = 0u;
    At<unsigned>(matrix, 0x08) = 0u;
    At<unsigned>(matrix, 0x0c) = 0u;
    At<unsigned>(matrix, 0x10) = 0u;
    At<unsigned>(matrix, 0x14) = 0x3f800000u;
    At<unsigned>(matrix, 0x18) = 0u;
    At<unsigned>(matrix, 0x1c) = 0u;
    At<unsigned>(matrix, 0x20) = 0u;
    At<unsigned>(matrix, 0x24) = 0u;
    At<unsigned>(matrix, 0x28) = 0x3f800000u;
    At<unsigned>(matrix, 0x2c) = 0u;
    At<unsigned>(matrix, 0x3c) = 0x3f800000u;
    At<float>(matrix, 0x30) = ::nfs::frontend::widescreen::HudHalfWidth();
    At<unsigned>(matrix, 0x34) = 0x43700000u;
    At<unsigned>(matrix, 0x38) = 0u;

    ::nfs::CodeAt<BuildFn>(0x005848b0u)(
        self, At<unsigned>(record, 0x2c), placed, vector,
        At<unsigned short>(record, 0x20), scale);
    ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(placed, matrix, placed);

    // record+0x74 is unsigned: the `fild` under a `jge` that adds 2^32 is the
    // conversion MSVC emits for an unsigned word.
    const unsigned rawLimit = At<unsigned>(record, 0x74);
    long double wide = static_cast<long double>(static_cast<int>(rawLimit));
    if (static_cast<int>(rawLimit) < 0) {
        wide += 4294967296.0L;
    }
    float limit;
    {
        volatile float slot = static_cast<float>(wide);
        limit = slot;
    }
    if (limit == 0.0f) {
        const unsigned largest = 0x7f7fffffu;
        __builtin_memcpy(&limit, &largest, sizeof limit);
    }

    const float measured =
        ::nfs::CodeAt<MeasureFn>(0x00586130u)(font, text, 0u, 0u, 0u);

    if (rawLimit != 0u && measured > limit &&
        (At<unsigned char>(record, 0x6c) & 0x10u) == 0u) {
        ::nfs::Named<IdentityFn>(&::nfs::math::Identity_4450c0)(squeeze);
        At<float>(squeeze, 0x00) = static_cast<float>(
            static_cast<long double>(limit) /
            static_cast<long double>(measured));
        ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(placed, placed, squeeze);
    }

    ::nfs::Named<EmitFn>(&::nfs::frontend::EmitGlyphs_59ac60)(font, vector, text, record, placed,
                                       second, third);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a4390, nfs::frontend::DrawTextField_5a4390);
NFS_DIAGNOSTIC_CODE(0x005a4390, nfs::frontend::DrawTextField_5a4390);
