#include "game/sim/cinematic_storage.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::b17 {

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17

// ========================================================== msvc ====

namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::frontend {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00525B20, 8 callers. A predicate over four globals.
//
// The scan of the eight bytes at +2 stops at the first non-zero one, and only
// that one gets the extra questions; the fall-through answer, and the answer
// to every other shape of the state, is whether 0x0091CAE4 holds anything.
//
// The original answers in al alone -- `setne al` on one path, `mov al,1` on
// the other -- so the answer is a bool and the high bytes of eax are the loop
// counter's leavings.
bool Test_525b20(unsigned char allow) {
    const unsigned char* const state = Global<const unsigned char*>(NFS_AT(bss_0091CAE0));

    if (state[0] == 0u) {
        for (unsigned index = 0u; index < 8u; ++index) {
            if (state[2 + index] != 0u) {
                if (allow != 0u && Global<void*>(::nfs::sim::CinematicDirectorAddress()) == nullptr &&
                    Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) == nullptr) {
                    return true;
                }
                break;
            }
        }
    }
    return ::nfs::frontend::ModalPackageDepthStorage() != 0u;
}

// 0x00581C20, 8 callers. Bring the object back to its starting state.
//
// The 0xFF fill covers [0, 0x116): 0x45 words by rep stosd and one more word
// by stosw. The two bytes above it, +0x116 and +0x117, are left alone, and so
// is everything from +0x195 up.
//
// The original clears [0x118, 0x138) and [0x138, 0x18C) twice, once before the
// fill and once after. Neither region overlaps the fill, so the first pass is
// what the inlining left behind; it is written out here in the same order
// rather than folded away, because the order is free and the argument that it
// is free is not.
void* NFS_THISCALL Reset_581c20(void* self) {
    auto* const record = static_cast<FECustomizationRecord*>(self);
    unsigned* const middle = &record->field_118;
    unsigned* const upper = &record->field_138;

    ::nfs::ZeroWordsBlock(middle, 8u);
    ::nfs::ZeroWordsBlock(upper, 0x15u);

    At<unsigned char>(self, 0x194) = 0xffu;

    ::nfs::FillWords(&record->field_0[0], 0xffffffffu, 0x45u);
    record->field_114 = 0xffffu;

    ::nfs::ZeroWordsBlock(middle, 8u);
    ::nfs::ZeroWordsBlock(upper, 0x15u);

    record->field_18c = 0u;
    record->field_190 = 0u;
    return self;
}


using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00525b20, nfs::frontend::Test_525b20);
NFS_DIAGNOSTIC_CODE(0x00525b20, nfs::frontend::Test_525b20);
NFS_BIND_CODE(0x00581c20, nfs::frontend::Reset_581c20);
NFS_DIAGNOSTIC_CODE(0x00581c20, nfs::frontend::Reset_581c20);
