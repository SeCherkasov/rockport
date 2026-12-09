#include "core/field.h"
#include "game/frontend/flow/availability_override.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// TestWithGlobal, zFe2.obj.

namespace nfs::frontend {

// 0x0058A5C0, 46 bytes. 0x005769C0 (cdecl) takes the second to fourth
// words; its answer, with the first word before it and the third and
// fourth after it, goes to 0x00576670 (cdecl) — the original reuses the
// two words it already pushed. The byte answer is or-ed with the byte at
// 0x00926124. cdecl, bare `ret`.
using Make58a5c0Fn = unsigned(unsigned b, unsigned c, unsigned d);
using Test58a5c0Fn = unsigned char(unsigned a, unsigned made, unsigned c,
                                   unsigned d);

unsigned char TestWithGlobal_58a5c0(unsigned a, unsigned b, unsigned c,
                                    unsigned d) {
    const unsigned made = ::nfs::CodeAt<Make58a5c0Fn>(0x005769c0u)(b, c, d);
    const unsigned char answer =
        ::nfs::CodeAt<Test58a5c0Fn>(0x00576670u)(a, made, c, d);
    return answer | ::nfs::frontend::ContentAvailabilityOverride::Byte();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058a5c0, nfs::frontend::TestWithGlobal_58a5c0);
NFS_DIAGNOSTIC_CODE(0x0058a5c0, nfs::frontend::TestWithGlobal_58a5c0);
