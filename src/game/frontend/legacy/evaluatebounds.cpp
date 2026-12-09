#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/map/world_map_screen.h"
#include "game/frontend/widescreen.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/map/worldmap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PlaceElementCentre_525050(void* element, float across, float down);
}  // namespace nfs::frontend
namespace nfs::math {
}  // namespace nfs::math



// EvaluateBounds, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline long double Wide(float value) {
    return value;
}

}  // namespace


// 0x00552DA0 -- thiscall, bare `ret`: no stack arguments.
// One turn of the per-frame check that decides whether the thing at `this` is
// inside the box the two globals describe, and drives everything that follows
// from that answer.
//
// The two boxes are built on the stack. The first is a plain copy of the pair
// of floats at self+0x144 / +0x148, each nudged by a constant. The second is
// the pair at self+0x14C / +0x150, each shrunk by the sum of the absolute
// values of two doubles from 0x0089EB80..0x0089EB98 -- doubles, not floats,
// and summed at eighty bits before the single rounding that the `fstp DWORD`
// performs. The two `fxch st(1)` the original emits back to back cancel and
// are not written out.
//
// The two scalars handed alongside are the same shape twice: an integer
// counter at 0x00987F54 / 0x00987F58 converted to floating point and reduced
// by a float at 0x00894B40 / 0x00894B38. MSVC keeps their bit patterns in ebp
// and edi across the whole body and pushes them again, unchanged, to
// 0x00525050 further down; they are ordinary floats and are kept as such here.
//
// Object fields read: +0x10 an identifier, +0x124 a node, +0x15C a mode,
// +0x170 a suppression flag that skips the whole body, +0x173 a flag this
// body owns, +0x144..+0x150 the two coordinate pairs.
//
// Globals: 0x0091CFB9 the answer, kept for other subsystems; 0x00987F70 a
// gate that decides whether +0x173 may be lowered on the way out -- note that
// the tail runs even on the suppressed path, which is why it sits after the
// join and not inside the branch.
//
// The caller does not read eax, so nothing is returned.
void NFS_THISCALL EvaluateBounds_552da0(void* self) {
    auto* const worldmap = static_cast<::nfs::frontend::WorldMap*>(self);
    using TestFn = unsigned char(float, float, void*, void*);
    using ActFn = void NFS_THISCALL(void*);
    using PlaceFn = void(void*, float, float);

    if (worldmap->field_170 == 0) {
        const float first = static_cast<float>(
            static_cast<long double>(input::CursorState::Global().x) -
            Wide(::nfs::frontend::widescreen::HudHalfWidth()));
        const float second = static_cast<float>(
            static_cast<long double>(input::CursorState::Global().y) -
            Wide(::nfs::frontend::FrontendReferenceHalfHeight()));

        float near_box[2];
        near_box[0] = static_cast<float>(Wide(worldmap->field_144) +
                                         Wide(NFS_OBJ(rdata_00899E70, .field_00)));
        near_box[1] = static_cast<float>(Wide(worldmap->field_148) +
                                         Wide(NFS_OBJ(rdata_00899E68, .field_00)));

        float far_box[2];
        const long double first_pad = __builtin_fabsl(NFS_OBJ(rdata_0089EB98)) +
                                      __builtin_fabsl(NFS_OBJ(rdata_0089EB90));
        far_box[0] =
            static_cast<float>(Wide(worldmap->field_14c) - first_pad);
        const long double second_pad = __builtin_fabsl(NFS_OBJ(sharedDoubleNegative32)) +
                                       __builtin_fabsl(NFS_OBJ(rdata_0089EB80));
        far_box[1] =
            static_cast<float>(Wide(worldmap->field_150) - second_pad);

        if (::nfs::CodeAt<TestFn>(0x005158b0u)(first, second, near_box, far_box) != 0) {
            *reinterpret_cast<unsigned char*>(NFS_AT(bss_0091CFB9)) = 1;
            FEObject::ShowTree(reinterpret_cast<FEObject*>(worldmap->field_124));
            if (reinterpret_cast<WorldMapScreen*>(self)->FindNearestMarker() != 0) {
                reinterpret_cast<::nfs::frontend::WorldMapScreen*>(self)->PublishPrompts();
            }

            if (At<int>(self, 0x15c) == 0) {
                ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceElementCentre_525050)(worldmap->field_124, first,
                                                    second);
                if (input::CursorState::Global().buttons[0].held != 0) {
                    worldmap->field_173 = 1;
                }
            }

            // Read again: the call above can have changed it.
            if (At<int>(self, 0x15c) != 0 &&
                ::nfs::frontend::FrontendCursor::IsInside<2>(near_box, far_box) != 0) {
                ScreenEventQueue::QueueForName(
                    reinterpret_cast<const ScreenPackageStack*>(*reinterpret_cast<void**>(NFS_AT(publishedFrontendController))),
                    0x0c407210u, reinterpret_cast<const char*>(At<int>(self, 0x10)), -1, 0xff);
            }
        } else {
            *reinterpret_cast<unsigned char*>(NFS_AT(bss_0091CFB9)) = 0;
            FEObject::HideTree(reinterpret_cast<FEObject*>(worldmap->field_124));
        }
    }

    if (input::CursorState::Global().buttons[0].held == 0) {
        worldmap->field_173 = 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00552da0, nfs::frontend::EvaluateBounds_552da0);
NFS_DIAGNOSTIC_CODE(0x00552da0, nfs::frontend::EvaluateBounds_552da0);
