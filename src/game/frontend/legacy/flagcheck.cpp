#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/widescreen.h"
#include "game/input/bindings/cursor_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x0054E840 and five copies: six neighbouring flag bytes at 0x00987F70, one
// per copy, each guarding the same test. When the flag is clear the answer is
// false and nothing else happens; when it is set, the two counters at
// 0x00987F54 and 0x00987F58 are turned into floats, each less a constant of
// its own, and 0x0054E760 answers from them and from the argument.
//
// The six samples are held, pressed and released for each of two buttons.

namespace nfs::frontend {
namespace {

// The answer of 0x0054E760: two floats and a word, and the caller cleans up.
using TestFn = unsigned char(float first, float second, unsigned argument);

}  // namespace

template <unsigned Sample>
unsigned char CheckCounters(unsigned argument) {
    if (input::CursorState::ButtonFlag<Sample>(input::CursorState::Global()) == 0u) {
        return 0u;
    }
    const float second = static_cast<float>(input::CursorState::Global().y) -
                         ::nfs::frontend::FrontendReferenceHalfHeight();
    const float first = static_cast<float>(input::CursorState::Global().x) -
                        widescreen::HudHalfWidth();
    return ::nfs::CodeAt<TestFn>(0x0054e760u)(first, second, argument) != 0u ? 1u
                                                                        : 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054e840, nfs::frontend::CheckCounters<0>);
NFS_DIAGNOSTIC_CODE(0x0054e840, nfs::frontend::CheckCounters<0>);
NFS_BIND_CODE(0x0054e890, nfs::frontend::CheckCounters<1>);
NFS_DIAGNOSTIC_CODE(0x0054e890, nfs::frontend::CheckCounters<1>);
NFS_BIND_CODE(0x0054e8e0, nfs::frontend::CheckCounters<2>);
NFS_DIAGNOSTIC_CODE(0x0054e8e0, nfs::frontend::CheckCounters<2>);
NFS_BIND_CODE(0x0054e930, nfs::frontend::CheckCounters<3>);
NFS_DIAGNOSTIC_CODE(0x0054e930, nfs::frontend::CheckCounters<3>);
NFS_BIND_CODE(0x0054e980, nfs::frontend::CheckCounters<4>);
NFS_DIAGNOSTIC_CODE(0x0054e980, nfs::frontend::CheckCounters<4>);
NFS_BIND_CODE(0x0054e9d0, nfs::frontend::CheckCounters<5>);
NFS_DIAGNOSTIC_CODE(0x0054e9d0, nfs::frontend::CheckCounters<5>);
