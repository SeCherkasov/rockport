#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/nis_car_light_size.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/car/render/cop_light_flicker_tuning.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/car/render/car_headlight_projection.h"
#include "game/render/lighting/light_flare_renderer.h"
#include "game/render/lighting/light_context.h"
#include "game/car/render/car_flare_renderer.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::car {
long double coplightflicker(float base, int scale);
}
namespace nfs::math {
long double SineOfRadians(float radians);
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}
namespace nfs::sweep26 {
void RestoreShaperRig(void* destination, unsigned index, const void* source);
}

namespace nfs::car {
struct __attribute__((may_alias)) CarFlareRenderer::RenderArguments {
    ::nfs::render::SceneView* volatile view;
    const float* volatile place;
    const void* volatile pose;
    int volatile flags;
    int volatile headlights;
    int volatile filter;
};
struct CarFlareRenderer::LampState {
    void* block;
    const float* projectedCentre;
    int kindTwo;
    int whiteOn;
    int index;
    volatile float time;
    volatile float left;
    volatile float right;
    volatile float brakeLeft;
    volatile float glow;
    volatile float brakeRight;
    volatile float reverse;
    volatile float reverseToo;
    volatile float copRed;
    volatile float copBlue;
    volatile float copWhite;
    volatile float flicker;
};
namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return At<T>(reinterpret_cast<void*>(address), 0);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

template <class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
using PublishDynamicLight = void(void* object, unsigned index,
    float red, float green, float blue, float size, const void* point);

}  // namespace

void CarFlareRenderer::Render(::nfs::world::CarRenderInfo& info,
        ::nfs::render::SceneView& view, const float* place, const void* pose,
        int flags, int headlights, int filter) {
    RenderArguments arguments{&view, place, pose, flags, headlights, filter};
    RenderBorrowed(info, arguments);
}
void CarFlareRenderer::RenderBorrowed(::nfs::world::CarRenderInfo& info,
        RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 24);
    static_assert(offsetof(RenderArguments, filter) == 20);
    LampState state;
    if (!PreparePose(info, arguments, state)) return;
    if (!IsVisible(info, arguments, state)) return;
    ConfigureLamps(info, arguments, state);
    RenderLamps(info, arguments, state);
    RenderDynamicLight(arguments, state);
}

bool CarFlareRenderer::PreparePose(::nfs::world::CarRenderInfo& info,
        RenderArguments& arguments, LampState& state) {
    auto* const car_render_info = &info;
    void* const self = &info;
    // 0x00742962..0x0074297C: the blink clock, rounded to float.
    state.time =
        ::nfs::sim::SimulationClock::ElapsedSeconds() +
        car_render_info->field_10c;

    // 0x0074296D..0x007429AD: 0x40 bytes out of the frame pool at
    // 0x00915F84 (end at 0x00915F88); when it is spent the overflow is
    // counted at 0x00915F98, 0x00915F94 raised and nothing is drawn.
    const unsigned cursor = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
    const unsigned advanced = cursor + 0x40u;
    if (!(advanced < Global<unsigned>(::nfs::render::FrameArenaLimitAddress()))) {
        const unsigned overflow = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + 0x40u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = overflow;
        return false;
    }
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = advanced;
    state.block = reinterpret_cast<void*>(cursor);
    void* const block = state.block;
    if (block == nullptr) {
        return false;
    }

    // 0x007429B3..0x007429EB: the pose copied in, the place as its
    // translation row, then the textured headlights when asked for.
    ::nfs::math::CopyMatrix4x4_444fe0(block, arguments.pose);
    const float* const place = arguments.place;
    state.projectedCentre = place;
    At<unsigned>(block, 0x30) = Read<unsigned>(place, 0);
    At<unsigned>(block, 0x34) = Read<unsigned>(place, 4);
    At<unsigned>(block, 0x38) = Read<unsigned>(place, 8);
    const int headlights = arguments.headlights;
    At<unsigned>(block, 0x3c) = 0x3f800000u;
    if (headlights != 0) {
        CarHeadlightProjection::Render(arguments.view, block);
    }

    return true;
}

bool CarFlareRenderer::IsVisible(::nfs::world::CarRenderInfo& info,
        RenderArguments& arguments, LampState& state) {
    auto* const car_render_info = &info;
    void* const self = &info;
    // 0x007429F0..0x00742A14: count the car at +0x54 of the view.
    void* const owner = car_render_info->field_88;
    if (owner != nullptr && At<int>(owner, 0x94) == 1 &&
        (car_render_info->field_1620 & 0x1000u) != 0) {
        ++arguments.view->unknown54;
    }

    // 0x00742A19..0x00742A4D: too small on screen -- nothing more. In view
    // mode 3 the size is scaled by 0x008B2EE8 through _ftol.
    float radius;
    __builtin_memcpy(&radius, &car_render_info->field_17a8, sizeof radius);
    int pixels = arguments.view->ProjectedSphereSize(
        state.projectedCentre, radius);
    if (::nfs::render::SceneViewLayout::RequestedCameraMode() == 3) {
        pixels = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(pixels) *
                                      Constant(NFS_AT(rdata_008B2EE4, 0x4)));
    }
    if (pixels < static_cast<int>(arguments.view->minimumPixelSize)) {
        return false;
    }
    if (static_cast<::nfs::render::SceneView*>(arguments.view)->ClassifyBounds(Offset(self, 0x90), Offset(self, 0xa0), state.block) == 0) {
        return false;
    }

    return true;
}

void CarFlareRenderer::ConfigureLamps(::nfs::world::CarRenderInfo& info,
        RenderArguments& arguments, LampState& state) {
    auto* const car_render_info = &info;
    void* const self = &info;
    volatile float& time = state.time;
    volatile float& left = state.left;
    volatile float& right = state.right;
    volatile float& brakeLeft = state.brakeLeft;
    volatile float& glow = state.glow;
    volatile float& brakeRight = state.brakeRight;
    volatile float& reverse = state.reverse;
    volatile float& reverseToo = state.reverseToo;
    volatile float& copRed = state.copRed;
    volatile float& copBlue = state.copBlue;
    volatile float& copWhite = state.copWhite;
    volatile float& flicker = state.flicker;
    int& whiteOn = state.whiteOn;
    // 0x00742A6F..0x00742A94: whether the car's record in the table at
    // 0x009B09D8 (0xD0 bytes each, indexed by the word at [+0x84]) has
    // kind 2 at +0x94.
    const int* const slot = At<const int*>(self, 0x84);
    unsigned char* const table = Global<unsigned char*>(NFS_AT(bss_009B09D8));
    state.kindTwo =
        *reinterpret_cast<const int*>(table + *slot * 0xd0 + 0x94) == 2;

    // 0x00742A98..0x00742B15: the levels, E-0x64 .. E-0x40 of the frame.
    if (Global<int>(::nfs::sim::CinematicDirectorAddress()) != 0) {
        left = 0.0f;
        right = 0.0f;
    } else {
        left = 1.0f;
        right = 1.0f;
    }
    brakeLeft = 0.5f;    // E-0x54
    glow = 0.0f;         // E-0x4C
    brakeRight = 0.5f;   // E-0x50
    reverse = 0.0f;      // E-0x5C
    reverseToo = 0.0f;   // E-0x58
    copRed = 0.0f;       // E-0x6C
    copBlue = 0.0f;      // E-0x68
    copWhite = 0.0f;     // E-0x44
    whiteOn = 0;                    // E-0x40

    // 0x00742AC3..0x00742B6A: the caller's flags and three switches.
    unsigned wanted = static_cast<unsigned>(arguments.flags);
    if (Global<int>(NFS_AT(bss_009B092C)) != 0) {
        wanted |= 1u;
    }
    if (Global<int>(NFS_AT(bss_009B0930)) != 0) {
        wanted |= 2u;
    }
    if (Global<int>(NFS_AT(bss_009B0934)) != 0) {
        wanted |= 4u;
    }
    if ((wanted & 1u) != 0) {
        left = Wide(left) + Constant(NFS_AT(sharedUnitAndBaseInterface));
        right = Wide(right) + Constant(NFS_AT(sharedUnitAndBaseInterface));
    } else if ((wanted & 8u) != 0) {
        left = 0.0f;
        right = 0.0f;
    }
    if ((wanted & 2u) != 0) {
        brakeLeft = 1.5f;
        glow = 1.0f;
        brakeRight = 1.5f;
    }

    // 0x00742B86..0x00742CE0: the lamps on (+0x1620) and broken (+0x1624).
    const unsigned on = car_render_info->field_1620;
    const unsigned broken = car_render_info->field_1624;
    if ((on & 1u) != 0) {
        left = 1.0f;
    }
    if ((broken & 1u) != 0) {
        left = 0.0f;
    }
    if ((on & 2u) != 0) {
        right = 1.0f;
    }
    if ((broken & 2u) != 0) {
        right = 0.0f;
    }
    const unsigned onReverse = on & 0x40u;
    const unsigned brokenReverse = broken & 0x40u;
    if (onReverse != 0) {
        reverse = 1.0f;
    }
    if (brokenReverse != 0) {
        reverse = 0.0f;
    }
    if (onReverse != 0) {
        reverseToo = 1.0f;
    }
    if (brokenReverse != 0) {
        reverseToo = 0.0f;
    }
    if ((on & 8u) != 0) {
        brakeLeft = Wide(brakeLeft) + Constant(NFS_AT(rdata_008B2E8C));
    }
    if ((broken & 8u) != 0) {
        brakeLeft = 0.0f;
    }
    if ((on & 0x10u) != 0) {
        brakeRight = Wide(brakeRight) + Constant(NFS_AT(rdata_008B2E8C));
    }
    if ((broken & 0x10u) != 0) {
        brakeRight = 0.0f;
    }
    if ((on & 0x20u) != 0) {
        glow = 16.5f;
    }
    if ((broken & 0x20u) != 0) {
        glow = 0.0f;
    }
    if (onReverse != 0) {
        reverse = Wide(reverse) + Constant(NFS_AT(rdata_008B2E8C));
    }
    if (brokenReverse != 0) {
        reverse = 0.0f;
    }
    if ((on & 0x80u) != 0) {
        reverseToo = Wide(reverseToo) + Constant(NFS_AT(rdata_008B2E8C));
    }
    if ((broken & 0x80u) != 0) {
        reverseToo = 0.0f;
    }
    if ((on & 0x1000u) != 0) {
        copRed = Global<float>(NFS_AT(data_00903528));
    }
    if ((on & 0x2000u) != 0) {
        copBlue = Global<float>(NFS_AT(data_0090352C));
    }
    if ((on & 0x4000u) != 0) {
        copWhite = Global<float>(NFS_AT(data_00903530));
        whiteOn = 1;
    }
    if ((broken & 0x1000u) != 0) {
        copRed = 0.0f;
    }
    if ((broken & 0x2000u) != 0) {
        copBlue = 0.0f;
    }
    if ((broken & 0x4000u) != 0) {
        copWhite = 0.0f;
    }

    // 0x00742CF6..0x00742D0E: the flicker of this moment (0x00738300).
    // The word the original reads at [+0x84]+0x300 into E-0x18 is written
    // over before any read and is not kept here.
    flicker =
        ::nfs::car::coplightflicker(time, 0);
    state.index = 0;

}

bool CarFlareRenderer::ResolveLevel(LampState& state, unsigned hash, volatile float& level, bool& full) {
    volatile float& time = state.time;
    volatile float& left = state.left;
    volatile float& right = state.right;
    volatile float& brakeLeft = state.brakeLeft;
    volatile float& glow = state.glow;
    volatile float& brakeRight = state.brakeRight;
    volatile float& reverse = state.reverse;
    volatile float& reverseToo = state.reverseToo;
    volatile float& copRed = state.copRed;
    volatile float& copBlue = state.copBlue;
    volatile float& copWhite = state.copWhite;
    volatile float& flicker = state.flicker;
    int& whiteOn = state.whiteOn;
    int& index = state.index;
    switch (hash) {
    case 0x31a66786u:
        level = brakeLeft;
        break;
    case 0xbf700a79u:
        level = brakeRight;
        break;
    case 0x7a5b2f25u:
        level = reverse;
        break;
    case 0x7adf7ef8u:
        level = reverseToo;
        break;
    case 0xa2a2fc7cu:
        level = glow;
        break;
    case 0x28cd78f5u:
        // 0x007431DD: full, past both range tests.
        level = 1.0f;
        full = true;
        break;
    case 0x9db90133u:
        // 0x007430AF..0x007430CC
        if (whiteOn != 0) {
            level = Wide(flicker) * left;
        } else {
            level = left;
        }
        break;
    case 0xd09091c6u:
        // 0x00743197..0x007431B3
        if (whiteOn != 0) {
            level = (Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - flicker) * right;
        } else {
            level = right;
        }
        break;
    case 0x1e4150b4u:
    case 0x41489594u:
    case 0x6a52a241u:
    case 0xe662c161u: {
        // 0x00742DD8, 0x00742E81, 0x00742F3A, 0x007430F4: two sines,
        // one on the period at 0x009B3504, one on 0x009B0BD0 with a
        // phase; the counter at 0x009B3718 advances modulo 0x0090353C.
        // The red pair takes the phase at 0x009B0974, the blue pair
        // the one at 0x009B27E0; 0x1E4150B4 and 0xE662C161 keep the
        // product in their colour's level.
        const int next =
            (Global<int>(NFS_AT(bss_009B3718)) + 1) % ::nfs::car::ReadCopLightFlickerPeriod();
        const bool red = hash == 0x1e4150b4u || hash == 0x41489594u;
        const float phase = red ? Global<float>(NFS_AT(bss_009B0974))
                                : Global<float>(NFS_AT(bss_009B27E0));
        const float first =
            Wide(Constant(NFS_AT(vehicleRenderTurnConstants))) / NFS_OBJ(bss_009B3504, .field_00) *
                time +
            Constant(NFS_AT(sharedHalfPi));
        Global<int>(NFS_AT(bss_009B3718)) = next;
        volatile float swing =
            ::nfs::math::SineOfRadians(first);
        const float second =
            Wide(Constant(NFS_AT(vehicleRenderTurnConstants))) / NFS_OBJ(bss_009B0BD0) *
                time +
            phase + Constant(NFS_AT(sharedHalfPi));
        const long double gate =
            ::nfs::math::SineOfRadians(second);
        volatile float& colour = red ? copRed : copBlue;
        const bool keep = hash == 0x1e4150b4u || hash == 0xe662c161u;
        if (gate > Constant(NFS_AT(sharedFloat0p2))) {
            if (keep) {
                colour = Wide(swing) * swing * colour;
                level = colour;
            } else {
                level = Wide(swing) * swing * colour;
            }
        } else {
            if (keep) {
                colour = Wide(Constant(NFS_AT(sharedFloatZero))) * colour;
                level = colour;
            } else {
                level = Wide(Constant(NFS_AT(sharedFloatZero))) * colour;
            }
        }
        break;
    }
    case 0xb4348dbau: {
        // 0x0074300F..0x0074309D: the white strobe, three sines.
        const int next =
            (Global<int>(NFS_AT(bss_009B3718)) + 1) % ::nfs::car::ReadCopLightFlickerPeriod();
        const float first =
            Wide(Constant(NFS_AT(vehicleRenderTurnConstants))) / NFS_OBJ(bss_009B3504, .field_00) *
                time +
            Constant(NFS_AT(sharedHalfPi));
        Global<int>(NFS_AT(bss_009B3718)) = next;
        volatile float swing =
            ::nfs::math::SineOfRadians(first);
        const int nextFlicker =
            (Global<int>(NFS_AT(copLightFlickerCounter)) + 1) % ::nfs::car::ReadCopLightFlickerPeriod();
        const float second =
            (static_cast<long double>(index) *
                 ::nfs::car::CopLightFlickerScale() +
             time) *
                ::nfs::car::CopLightFlickerMultiplier() +
            Constant(NFS_AT(sharedHalfPi));
        Global<int>(NFS_AT(copLightFlickerCounter)) = nextFlicker;
        const long double wave =
            ::nfs::math::SineOfRadians(second);
        const float third = wave * (Wide(swing) * swing) * copWhite *
                            Constant(NFS_AT(data_00903540));
        level = ::nfs::math::SineOfRadians(third);
        break;
    }
    default:
        // 0x0074323D: counted, not drawn.
        return false;
    }

    return true;
}

void CarFlareRenderer::RenderLamps(::nfs::world::CarRenderInfo& info,
        RenderArguments& arguments, LampState& state) {
    auto* const car_render_info = &info;
    void* const self = &info;
    const int kindTwo = state.kindTwo;
    int& index = state.index;
    // 0x00742D12..0x0074324E: every flare record on the list at +0x104.
    void* const sentinel = Offset(self, 0x104);
    for (void* flare = car_render_info->field_104; flare != sentinel;
         flare = *static_cast<void**>(flare)) {
        const unsigned hash = At<unsigned>(flare, 0x8);
        float scale = 1.0f;  // E-0x3C
        if (kindTwo != 0 && At<unsigned char>(flare, 0x2c) == 1) {
            At<unsigned char>(flare, 0x2c) = 2;
        }
        if ((arguments.filter & 2) != 0 && At<unsigned char>(flare, 0x2c) != 1) {
            continue;
        }
        const int lit = arguments.filter & 1;
        if (lit != 0) {
            const signed char kind = At<signed char>(flare, 0x2c);
            if (kind < 5 || kind > 12) {
                continue;
            }
            scale = 10.0f;
        }

        // 0x00742D90..0x007431B7: the level by hash, into E-0x74.
        volatile float level;
        bool full = false;
        if (!ResolveLevel(state, hash, level, full)) {
            ++index;
            continue;
        }

        // 0x007431BB..0x007431DB: nothing at or below 0 (NaN too); above
        // 1 it is 1.
        if (!full) {
            if (!(level > Constant(NFS_AT(sharedFloatZero)))) {
                ++index;
                continue;
            }
            if (level > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
                level = 1.0f;
            }
        }

        // 0x007431E5..0x0074323A
        if (arguments.headlights == 0) {
            ::nfs::render::LightFlareRenderer::Render(
                *arguments.view, flare, state.block, level, 0, lit != 0 ? 1 : 0, 0.0f, 0,
                scale);
        } else {
            ::nfs::render::LightFlareRenderer::Render(
                *arguments.view, flare, state.block, level, 1, 2, __builtin_bit_cast(float, car_render_info->field_1178), 0,
                1.0f);
        }
        ++index;
    }

}

void CarFlareRenderer::RenderDynamicLight(RenderArguments& arguments, LampState& state) {
    volatile float& copRed = state.copRed;
    volatile float& copBlue = state.copBlue;
    // 0x00743254..0x007432A2: a light for the player's view only, at the
    // place or, with the byte at 0x009B0978 set, at the place moved by
    // 0x009B097C and sized by 0x00903548.
    if (arguments.view->index != 1 || arguments.headlights != 0) {
        return;
    }
    const float* const place = arguments.place;
    const float unit = Constant(NFS_AT(sharedUnitAndBaseInterface));
    float moved[3];
    moved[0] = NFS_OBJ(nisCarLightPositionX) + place[0];
    moved[1] = NFS_OBJ(nisCarLightPositionY) + place[1];
    moved[2] = NFS_OBJ(nisCarLightPositionZ) + place[2];
    const void* point = place;
    float size = unit;
    if (Global<unsigned char>(NFS_AT(nisCarLightOverrideStorage)) != 0) {
        point = moved;
        size = __builtin_bit_cast(float, ::nfs::car::NisCarLightSizeBits());
    }

    // 0x007432B0..0x0074337E: red first, then blue, else the rig restored.
    // The original tests both once to choose and again to pick the colour;
    // the second pair cannot differ from the first.
    const unsigned lightIndex = NFS_OBJ(data_0090354C);
    auto& lightRigs = ::nfs::render::DynamicLightRigs();
    auto* const lights = &lightRigs.scene;
    if (copRed > Constant(NFS_AT(sharedFloatZero))) {
        ::nfs::CodeAt<PublishDynamicLight>(0x004fc990u)(
            lights, lightIndex, 0.8f, 0.2f, 0.0f,
            static_cast<float>(Wide(size) * copRed), point);
    } else if (copBlue > Constant(NFS_AT(sharedFloatZero))) {
        ::nfs::CodeAt<PublishDynamicLight>(0x004fc990u)(
            lights, lightIndex, 0.2f, 0.2f, 0.8f,
            static_cast<float>(Wide(size) * copBlue), point);
    } else {
        ::nfs::sweep26::RestoreShaperRig(
            lights, lightIndex, &lightRigs.restore);
    }
}

struct CarFlareRendererEntries {
    __attribute__((used, noinline)) static void Render(void* self, void* arguments) {
        CarFlareRenderer::RenderBorrowed(*static_cast<::nfs::world::CarRenderInfo*>(self),
            *static_cast<CarFlareRenderer::RenderArguments*>(arguments));
    }
};

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeBluePoliceFlarePhase() {
    NFS_OBJ(bss_009B27E0) = 0x40490fdbu;
}

void InitializePoliceFlarePhasePeriod() {
    NFS_OBJ(bss_009B0BD0) = std::bit_cast<float>(0x3f490fdbu);
}

void InitializePoliceFlareSwingPeriod() {
    NFS_OBJ(bss_009B3504, .field_00) = std::bit_cast<float>(0x3e860a92u);
}

}  // namespace nfs::car

namespace nfs::world {
// Native 0x742950: held ECX and six borrowed caller cells, RET 24.
__attribute__((naked, noinline)) void NFS_THISCALL RenderFlares_742950(
    [[maybe_unused]] void* self, [[maybe_unused]] void* view,
    [[maybe_unused]] const float* place, [[maybe_unused]] const void* pose,
    [[maybe_unused]] int flags, [[maybe_unused]] int headlights,
    [[maybe_unused]] int filter) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $24"
                 :: "i"(&::nfs::car::CarFlareRendererEntries::Render));
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00742950, nfs::world::RenderFlares_742950);
NFS_DIAGNOSTIC_CODE(0x00742950, nfs::world::RenderFlares_742950);

NFS_BIND_CODE(0x0088b7b0, nfs::car::InitializeBluePoliceFlarePhase);
NFS_DIAGNOSTIC_CODE(0x0088b7b0, nfs::car::InitializeBluePoliceFlarePhase);
NFS_BIND_CODE(0x0088b7c0, nfs::car::InitializePoliceFlarePhasePeriod);
NFS_DIAGNOSTIC_CODE(0x0088b7c0, nfs::car::InitializePoliceFlarePhasePeriod);
NFS_BIND_CODE(0x0088b7d0, nfs::car::InitializePoliceFlareSwingPeriod);
NFS_DIAGNOSTIC_CODE(0x0088b7d0, nfs::car::InitializePoliceFlareSwingPeriod);

#endif
