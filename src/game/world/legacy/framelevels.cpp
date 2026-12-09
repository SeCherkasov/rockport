#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/world/scenery/screen_effect_views.h"
#include "game/init/game_flow_control.h"
#include "game/world/legacy/rain.h"
// The per-frame step of the levels the world keeps for the frame it is about
// to draw.
//
// 0x00758100 is thiscall with no stack arguments -- a bare `ret` -- and it
// does nothing at all unless the mode word at 0x00925E90 is six. What it keeps
// is four pairs and a small state machine:
//
//  * 0x009B0A50, an angle wound on by 45 a second and wrapped at 360;
//  * +0x369C and +0x36A0, a target and the value easing toward it at 0.005 a
//    step, snapped to nought once it has fallen under 0.05;
//  * +0x3694 and +0x3698, two heights taken under the point the object at
//    [+0x288]+0x40 stands on -- the second one from the terrain when the first
//    came back at or below nought;
//  * +0x28C and +0x290, the two eased levels those heights feed, each one a
//    step of size 1/(1/delta) and 1/(10/delta) toward its height, floored at
//    nought and ceilinged at one.
//
// The subsystem is settled by the globals rather than by the calls: 0x009B0A50
// is shared with 0x0073CAD0, 0x009B0A30 with 0x0073CC80 and 0x009B0A3C with
// 0x00749DC0, and all three of those are already in `world`; only two, four
// and three functions of the whole image touch them.
//
// Five of the original's stores are `fst` rather than `fstp`: the narrow value
// lands in memory while the wide one stays on the register stack and goes on
// into the comparison that follows. Each of those is two values here, and
// where the original reloads the narrow one afterwards the narrowing is forced
// through a volatile slot rather than left to the type.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
float Clamp_7539d0(float acrossValue, float downValue);;
using Clamp_7539d0Fn = float(float acrossValue, float downValue);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL Probe_74a070(void* self);
void NFS_THISCALL Render_74a5d0(void* self);
}  // namespace nfs::world




namespace nfs::math {
void NFS_THISCALL PublishFacingSegment_74a160(void* self);
}  // namespace nfs::math

namespace nfs::sweep19 {
float TerrainHeightAt_753ac0(float across, float down);
}  // namespace nfs::sweep19

namespace nfs::sweep41 {
void NFS_THISCALL StepWanderingMarks(void* self, void* record);
}  // namespace nfs::sweep41

namespace nfs::world {
void NFS_THISCALL Step_74acc0(void* self);
void NFS_THISCALL PlaceScatteredPointLowered_74a320(void* self, void* table);
}  // namespace nfs::world

namespace nfs::world {

void NFS_THISCALL Setup_73cc80(void* self, float fraction);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0074B000 -- bare `ret`, two stack arguments, a flag word in eax.
using AskFn = unsigned(void*, unsigned);

// 0x007539D0 -- bare `ret`, two stack arguments. The caller's very next
// instruction is `fcom`, so the answer is taken at full width.
using SampleFn = float(float, float);

// 0x0074A070 and 0x0074A5D0 -- bare `ret`, thiscall with no stack arguments.
using StepFn = void NFS_THISCALL(void*);

}  // namespace

void NFS_THISCALL StepLevels_758100(void* self) {
    if (NFS_OBJ(publishedGameFlow, .state) != 6u) {
        return;
    }

    const float delta = Global<const float>(NFS_AT(bss_00925970));

    if (init::GameFlowControl::IsReady()) {
        // Three counters of the frame just drawn, each of them a word the
        // original converts as unsigned, and two levels behind them.
        //
        // The block is 0x50 bytes, not the 0x14 the six filled words take:
        // 0x007252F0 copies 0x14 words out of it into its object at +0x40
        // (`mov ecx,0x14; rep movs` at 0x00725312), so everything the copy
        // reaches is part of the argument. The original's own block ends on
        // the far end of its frame -- `lea edx,[esp+0x20]` at 0x007581D6
        // stands two pushes deep, which puts its base at frame+0x0c, and
        // frame+0x0c plus 0x50 is exactly where the frame ends.
        float record[20];
        record[0] = static_cast<float>(At<unsigned>(self, 0x34a8));
        record[1] = static_cast<float>(At<unsigned>(self, 0x34ac));
        record[2] = static_cast<float>(At<unsigned>(self, 0x34b0));
        record[3] = 128.0f;
        if (static_cast<int>(::nfs::render::SceneViewLayout::RequestedCameraMode()) >= 3 &&
            At<float>(self, 0x28c) > Global<const float>(NFS_AT(sharedFloatZero))) {
            record[4] =
                At<float>(self, 0x290) * Global<const float>(NFS_AT(rdata_008B2F28));
        } else {
            record[4] = At<float>(self, 0x290);
        }

        // The nineteenth word is the sixth the original fills, and it is the
        // one that matters: `mov DWORD PTR [esp+0x64],ebp` at 0x0075818D
        // writes a zero there (ebp was cleared at 0x0075817F), and the copy
        // lands it on the object's +0x8C, which 0x007253CB reads back as a
        // function pointer and calls. Zero is the legal "nothing to call"
        // value -- `test ecx,ecx; je 0x7253E5` guards it. Left uninitialised
        // it carried whatever the frame held, and the game jumped to it.
        record[19] = 0.0f;

        void* const owner = At<void*>(self, 0x288);
        ::nfs::world::SubmitScreenEffect(static_cast<ScreenEffectFrame*>(At<void*>(owner, 0x64)), 0u, record,
                                      1u, 0u);
        world::Step_74acc0(self);
        return;
    }

    sweep41::StepWanderingMarks(self, At<void*>(self, 0x288));

    // The angle is stored narrow and compared wide: `fst` at 0x0075820D keeps
    // it on the register stack for the test that follows.
    const long double wound =
        static_cast<long double>(Global<const float>(NFS_AT(data_00904AEC))) * delta +
        Global<const float>(NFS_AT(bss_009B0A50));
    NFS_OBJ(bss_009B0A50, .field_00) = static_cast<float>(wound);
    if (wound > Global<const float>(NFS_AT(sharedDegreesPerTurn))) {
        NFS_OBJ(bss_009B0A50, .field_00) = 0.0f;
    }

    if (RainUpdatesEnabled() == 0u) {
        void* const owner = At<void*>(self, 0x288);
        At<unsigned>(self, 0x240) = 0u;
        At<unsigned>(self, 0x23c) = 0u;
        const unsigned answer = ::nfs::CodeAt<AskFn>(0x0074b000u)(owner, 1u);
        At<unsigned>(self, 0x23c) = answer;
        if ((answer & 0x2u) != 0) {
            At<unsigned>(self, 0x240) = 1u;
            At<unsigned>(self, 0x23c) = 0u;
        }
        if (At<unsigned>(self, 0x23c) != 0u) {
            At<unsigned>(self, 0x23c) = 1u;
        }
        At<float>(self, 0x28c) = 0.0f;
        At<float>(self, 0x36a0) = 0.0f;
        return;
    }

    if (NFS_OBJ(bss_009B0A30) != 0u) {
        // A word copy in the original, and the same four bytes are read back
        // as a float two instructions further down -- so it goes through
        // StoreWord rather than through the coprocessor.
        ::nfs::StoreWord(self, 0x36a0u, Global<const unsigned>(NFS_AT(data_00904B38)));
    } else {
        // edi still carries the six the mode was tested against at the head,
        // so this is the same test again rather than a test against one.
        if (NFS_OBJ(publishedGameFlow, .state) != 6u) {
            At<float>(self, 0x369c) = 1.0f;
            return;
        }
        At<float>(self, 0x369c) =
            At<float>(self, 0x28c) == Global<const float>(NFS_AT(sharedFloatZero))
                ? Global<const float>(NFS_AT(sharedFloatZero))
                : Global<const float>(NFS_AT(data_00904B38));
    }

    {
        const long double target = At<float>(self, 0x369c);
        const float held = At<float>(self, 0x36a0);
        const long double eased =
            (target - held) * Global<const float>(NFS_AT(rdata_008B2F60)) + held;
        At<float>(self, 0x36a0) = static_cast<float>(eased);
        if (!(target > held) &&
            eased < Global<const float>(NFS_AT(sharedFloat0p05))) {
            At<float>(self, 0x36a0) = 0.0f;
        }
    }

    if (Global<unsigned>(NFS_AT(bss_009B2A90, __builtin_offsetof(::nfs::copy::Bss_009B2A90, field_0C))) != 0u &&
        Global<unsigned>(NFS_AT(bss_009B0C3C, __builtin_offsetof(::nfs::copy::Bss_009B0C3C, field_0C))) != 0u) {
        void* const stand = At<void*>(At<void*>(self, 0x288), 0x40);
        const float across = At<float>(stand, 0x40);
        const float down = At<float>(stand, 0x44);
        const long double sampled =
            ::nfs::Named<::nfs::world::Clamp_7539d0Fn>(&::nfs::world::Clamp_7539d0)(across, down);
        volatile float slot = static_cast<float>(sampled);
        At<float>(self, 0x3694) = slot;
        if (sampled > Global<const float>(NFS_AT(sharedFloatZero))) {
            At<float>(self, 0x3698) = slot;
        } else {
            At<float>(self, 0x3698) =
                sweep19::TerrainHeightAt_753ac0(across, down);
        }
        if (static_cast<int>(::nfs::render::SceneViewLayout::RequestedCameraMode()) >= 3) {
            volatile float scaled = static_cast<float>(
                static_cast<long double>(At<float>(self, 0x3694)) *
                Global<const float>(NFS_AT(earlySharedFloatOneEighth)));
            At<float>(self, 0x3694) = scaled;
        }
    }

    float step = delta;
    if (step == Global<const float>(NFS_AT(sharedFloatZero))) {
        step = 0.001f;
    }
    const long double inverse =
        static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) / step;

    {
        const float held = At<float>(self, 0x28c);
        const long double moved =
            (static_cast<long double>(At<float>(self, 0x3694)) - held) /
                (inverse * Global<const float>(NFS_AT(data_00904AC4))) +
            held;
        volatile float slot = static_cast<float>(moved);
        At<float>(self, 0x28c) = slot;
        if (At<float>(self, 0x3694) == Global<const float>(NFS_AT(sharedFloatZero)) &&
            moved < Global<const float>(NFS_AT(earlySharedFloat0p01))) {
            At<float>(self, 0x28c) = 0.0f;
        }
        if (At<float>(self, 0x28c) > Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) {
            At<float>(self, 0x28c) = 1.0f;
        }
    }

    {
        const float held = At<float>(self, 0x290);
        const long double moved =
            (static_cast<long double>(At<float>(self, 0x3698)) - held) /
                (inverse * Global<const float>(NFS_AT(data_00904AC8))) +
            held;
        volatile float slot = static_cast<float>(moved);
        At<float>(self, 0x290) = slot;
        if (At<float>(self, 0x3698) == Global<const float>(NFS_AT(sharedFloatZero)) &&
            moved < static_cast<long double>(
                        Global<const float>(NFS_AT(bss_009B0A3C))) +
                        Global<const float>(NFS_AT(earlySharedFloat0p01))) {
            ::nfs::StoreWord(self, 0x290u, Global<const unsigned>(NFS_AT(bss_009B0A3C)));
        }
        if (At<float>(self, 0x290) > Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) {
            At<float>(self, 0x290) = 1.0f;
        }
    }

    Setup_73cc80(self, At<float>(self, 0x28c));
    At<float>(self, 0x36a4) = 1.0f;
    Rain::UpdateFrame(static_cast<Rain*>(self));
    world::Step_74acc0(self);

    void* const holder = At<void*>(At<void*>(self, 0x288), 0x68);
    if (holder == nullptr ||
        (At<unsigned>(holder, 0x23c) == 0u &&
         At<unsigned>(holder, 0x240) == 0u)) {
        At<unsigned>(self, 0x280) = 0u;
        return;
    }

    switch (At<unsigned>(self, 0x280)) {
    case 0:
        At<unsigned>(self, 0x280) = 2u;
        ::nfs::Named<StepFn>(&::nfs::world::Probe_74a070)(self);
        math::PublishFacingSegment_74a160(self);
        {
            unsigned char* cursor = &At<unsigned char>(self, 0x3880);
            for (int left = 0xc8; left != 0; --left) {
                world::PlaceScatteredPointLowered_74a320(self, cursor);
                cursor += 0x20;
            }
        }
        ::nfs::Named<StepFn>(&::nfs::world::Render_74a5d0)(self);
        break;
    case 2:
        At<unsigned>(self, 0x280) = 1u;
        [[fallthrough]];
    case 1:
        math::PublishFacingSegment_74a160(self);
        ::nfs::Named<StepFn>(&::nfs::world::Render_74a5d0)(self);
        break;
    case 3:
        At<unsigned>(self, 0x280) = 1u;
        [[fallthrough]];
    default:
        ::nfs::Named<StepFn>(&::nfs::world::Render_74a5d0)(self);
        break;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00758100, nfs::world::StepLevels_758100);
NFS_DIAGNOSTIC_CODE(0x00758100, nfs::world::StepLevels_758100);
