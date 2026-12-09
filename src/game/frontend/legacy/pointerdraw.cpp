#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/time/published_clock_ticks.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/frontend/widescreen.h"
#include "game/input/controller.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);;
using Reset_6c0a30Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);
}  // namespace nfs::sweep06



// 0x0056FDB0, 1970 bytes, cdecl, bare `ret` -- two stack words, read as
// `[ebp+0x8]` and `[ebp+0xc]`. One caller: 0x00516F70. The frame is aligned
// (`and esp,0xfffffff0`) and 0x274 bytes deep; everything below is a local.
//
// It draws the pointer: a textured quad at the given screen position, with a
// transform chain built beside it.
//
// The head (0x0056FDBC..0x0056FE23):
//   * the byte at 0x0091CFB9 stops the whole thing;
//   * the position is compared against the pair at 0x0091CFB0 -- when it
//     moved, the timestamp at 0x0091D8D0 is stamped from 0x00925B14 and the
//     byte at 0x0091CFB8 is raised. The byte is cleared before the comparison,
//     not inside the arm;
//   * the idle time is turned into seconds (`fmul ds:0x890984`, 0.00025) and
//     measured against `ds:0x890D3C` (2.0). `test ah,0x41` with `jne` sends
//     "less", "equal" and "unordered" straight on and keeps only "greater"
//     for the mode test, so the refusal is `idle > 2.0 && mode != 3`. Neither
//     side can be a NaN here; the product is kept wide the way the
//     coprocessor keeps it.
//
// The body then builds seven 4x4 matrices on the frame -- five of them plain
// identities -- and multiplies them into one (0x0045ECF0 six times, which is
// the five-byte relay into 0x006BD900). The last of the six takes its operands
// the other way round: the first five are `Shuffle(work, work, X)` and the
// sixth is `Shuffle(work, translate(320,240), work)`.
//
// Nothing reads the product. 0x005703C1 sets the working matrix back to the
// identity and the frame ends there; the chain is kept because the original
// keeps it, and because 0x006BD900 is not ours to call for its answer alone.
//
// 0x0057038B..0x005703B8 are two loops that halve the texture's width and
// height until they reach zero and throw the answer away. MSVC inlined a
// round-up-to-a-power-of-two twice over and the result is dead in both cases;
// they are named here and not written, because they carry no behaviour.
//
// The tail (0x005703BA) is the quad: 0x006C0A30 fills it with its defaults,
// then the four corners, the four texture corners and the four colours are
// written over them, and 0x006D1260 draws it. The corner floats are computed
// twice each in the original (0x0057046F and 0x0057048B for one, 0x005704AC
// and 0x005704DE for the other) out of the same two integers; they are the
// same value both times and are written once here.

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

// The byte that stops the pointer being drawn at all.
constexpr auto kHidden = NFS_DATA_LOCATION(bss_0091CFB9);
// The position it was last drawn at.
constexpr auto kLastX = NFS_DATA_LOCATION(bss_0091CFB0);
constexpr auto kLastY = NFS_DATA_LOCATION(bss_0091CFB4);
// The byte raised on the frame the position changed.
constexpr auto kMoved = NFS_DATA_LOCATION(bss_0091CFB8);
// When it last changed, and the clock it is stamped from.
constexpr auto kSince = NFS_DATA_LOCATION(bss_0091D8D0);
constexpr auto kNow = NFS_DATA_LOCATION(publishedWallClockTicks);
// 0.00025 -- milliseconds into seconds -- and the two seconds it is measured
// against.
constexpr auto kTick = NFS_DATA_LOCATION(sharedQuarterMillisecond);
constexpr auto kFade = NFS_DATA_LOCATION(earlySharedFloatTwo);
// The game mode; three keeps the pointer up past the fade.
constexpr auto kMode = NFS_DATA_LOCATION(publishedGameFlow, 0x20);

// The pointer's texture, asked for by name hash.
constexpr unsigned kPointerTexture = 0x6b6a294fu;

// 0x00503400: cdecl, three stack words, bare `ret`. Still the original's.
using TextureFn = void*(unsigned hash, int first, int second);
// 0x0045ECF0: cdecl, three stack words. Ours: nfs::sweep06::Shuffle_45ecf0,
// which passes them on to 0x006BD900 as (first, third, second).
using ShuffleFn = void(void* first, void* second, void* third);
// 0x006C0A30: thiscall, no stack words, bare `ret`. Ours:
// nfs::render::Reset_6c0a30.
using ResetFn = void* NFS_THISCALL (void* quad);
// The original writes every cell out; there is no helper behind it, so this
// one is inlined away.
__attribute__((always_inline)) inline void Identity(float* m) {
    m[0] = 1.0f;  m[1] = 0.0f;  m[2] = 0.0f;  m[3] = 0.0f;
    m[4] = 0.0f;  m[5] = 1.0f;  m[6] = 0.0f;  m[7] = 0.0f;
    m[8] = 0.0f;  m[9] = 0.0f;  m[10] = 1.0f; m[11] = 0.0f;
    m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

}  // namespace

void DrawPointer_56fdb0(int x, int y) {
    if (!::nfs::input::controller::MousePointerEnabled()) return;
    if (Global<unsigned char>(NFS_LOCATION_ADDRESS(kHidden)) != 0u) {
        return;
    }

    const bool stayed = x == Global<int>(NFS_LOCATION_ADDRESS(kLastX)) && y == Global<int>(NFS_LOCATION_ADDRESS(kLastY));
    const int now = Global<int>(NFS_LOCATION_ADDRESS(kNow));
    Global<unsigned char>(NFS_LOCATION_ADDRESS(kMoved)) = 0u;
    if (!stayed) {
        Global<int>(NFS_LOCATION_ADDRESS(kSince)) = now;
        Global<unsigned char>(NFS_LOCATION_ADDRESS(kMoved)) = 1u;
    }

    const long double idle =
        static_cast<long double>(now - Global<int>(NFS_LOCATION_ADDRESS(kSince))) *
        Global<float>(NFS_LOCATION_ADDRESS(kTick));
    if (idle > Global<float>(NFS_LOCATION_ADDRESS(kFade)) && Global<int>(NFS_LOCATION_ADDRESS(kMode)) != 3) {
        return;
    }

    Global<int>(NFS_LOCATION_ADDRESS(kLastX)) = x;
    Global<int>(NFS_LOCATION_ADDRESS(kLastY)) = y;

    // 0x0056FE3E: the last matrix of the chain, and the only one with a
    // translation of its own.
    float screen[16];
    Identity(screen);
    screen[12] = ::nfs::frontend::widescreen::HudHalfWidth();
    screen[13] = 240.0f;

    void* const texture =
        ::nfs::Named<TextureFn>(&::nfs::render::GetTextureInfo_503400)(kPointerTexture, 1, 0);

    const float placedX = static_cast<float>(x);
    const float placedY = static_cast<float>(y);

    // 0x0056FEF8: the translation to the pointer's own corner.
    float place[16];
    Identity(place);
    place[12] = placedX;
    place[13] = placedY;

    // 0x0056FFAB, 0x0057005B and 0x005701E3: three identities that never
    // become anything else.
    float third[16];
    Identity(third);
    float fourth[16];
    Identity(fourth);
    float fifth[16];
    Identity(fifth);

    // 0x0057010B: the texture's own size, with the depth row flattened.
    float size[16];
    Identity(size);
    size[0] = static_cast<float>(At<short>(texture, 0x44));
    size[5] = static_cast<float>(At<short>(texture, 0x46));
    size[10] = 0.0f;

    // 0x0057029A.
    float work[16];
    Identity(work);

    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, work, place);
    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, work, third);
    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, work, fifth);
    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, work, fourth);
    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, work, size);
    ::nfs::Named<ShuffleFn>(&::nfs::sweep06::Shuffle_45ecf0)(work, screen, work);

    // 0x005703C1: the working matrix is put back and left alone.
    Identity(work);

    alignas(16) unsigned char quad[0x94];
    ::nfs::Named<::nfs::render::Reset_6c0a30Fn>(&::nfs::render::Reset_6c0a30)(quad);

    const float right =
        static_cast<float>(At<short>(texture, 0x44) + x);
    const float bottom =
        static_cast<float>(At<short>(texture, 0x46) + y);

    At<float>(quad, 0x00) = placedX;
    At<float>(quad, 0x04) = placedY;
    At<float>(quad, 0x10) = right;
    At<float>(quad, 0x14) = placedY;
    At<float>(quad, 0x20) = right;
    At<float>(quad, 0x24) = bottom;
    At<float>(quad, 0x30) = placedX;
    At<float>(quad, 0x34) = bottom;

    At<float>(quad, 0x40) = 0.0f;
    At<float>(quad, 0x44) = 0.0f;
    At<float>(quad, 0x48) = 1.0f;
    At<float>(quad, 0x4c) = 0.0f;
    At<float>(quad, 0x50) = 1.0f;
    At<float>(quad, 0x54) = 1.0f;
    At<float>(quad, 0x58) = 0.0f;
    At<float>(quad, 0x5c) = 1.0f;
    At<float>(quad, 0x60) = 1.0f;

    At<unsigned>(quad, 0x80) = 0x80808080u;
    At<unsigned>(quad, 0x84) = 0x80808080u;
    At<unsigned>(quad, 0x88) = 0x80808080u;
    At<unsigned>(quad, 0x8c) = 0x80808080u;

    ::nfs::render::FrontendQuadRenderer::Render(quad, texture, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056fdb0, nfs::frontend::DrawPointer_56fdb0);
NFS_DIAGNOSTIC_CODE(0x0056fdb0, nfs::frontend::DrawPointer_56fdb0);
