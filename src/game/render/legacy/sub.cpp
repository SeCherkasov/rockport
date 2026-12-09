#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/device/scene_effect_settings.h"
#include "platform/render.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/textures/profile_textures.h"
#include "game/string/string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/lighting/light_context.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Sub, zPlatform.obj.

// 0x006C60F0 -- slot 10 of vtable_008AF1F8, thiscall, no stack arguments, bare
// `ret`.
//
// The object owns two things this body uses and nothing else: a device at
// +0x48, whose own table carries the two slots called below, and a table of
// handles at +0x44, which is where every target comes from. That is the same
// pair src/game/render/device/platformhelpers2.cpp reaches through the host at
// 0x00982C80, and the call shape is the same as well -- three words pushed
// and none cleaned up afterwards, the device travelling as the first of them
// rather than in ecx.
//
// The first three quarters of the body are one block written out three times,
// once per global:
//
//   0x009829F0 -> handle +0xE0C
//   0x009829F4 -> handle +0xE34
//   0x009829F8 -> handle +0xE5C
//
// Each global holds a pointer; the source is that pointer's own first word at
// +0x18, and an empty global means the block is skipped entirely.
//
// Then a cached number. The word at 0x0098854C is a stamp: while it still
// equals 0x008F8310 nothing is recomputed, and when it does not, the float
// behind the pointer at 0x009B392C is multiplied by three cells --
// 0x008933D4, 0x00925970, 0x008ADFDC -- and added into the running total at
// 0x00988548, which is both the source and the destination of that `fadd`.
// The total is then handed to slot 0x78 as a word, exactly as the original
// pushes it (`mov edx,ds:0x988548`), so it is read here as a word and written
// through `::nfs::StoreWordAt`: the same four bytes are read as a float by the
// `fadd` above, and at -O3 strict aliasing would otherwise let the two ignore
// each other.
//
// The rest builds three numbers for slot 0x88 and is where the reading has to
// be careful. The entry it works from is `[0x00919648 + [0x00982A20 + 4] *
// 0x70]`, and an empty 0x00982A20 ends the body without touching the triple.
//
// The float at +0x290 of that entry is taken, and replaced by 0x00890CD4 when
// it is equal to zero -- `test ah,0x44` with `jp`, which leaves "equal" alone
// on the branch the jump does not take, so a NaN keeps its own value. That
// result is then replaced outright by 0x008FAE40 whenever 0x008FAE40 is at
// least zero: `test ah,0x1` with `jne`, the mask that throws "unordered" away
// together with "less", so the condition is a plain `>=`.
//
// The three outgoing numbers are the same shape three times, differing only in
// what goes in and what caps it:
//
//   0x008AF2B8 * b     capped by 0x0089096C
//   b*b + b*b          capped by 0x0089119C
//   b*b                capped by 0x0089119C
//
// In each, the original stores the number with `fst` and keeps it wide for the
// comparison against zero that follows -- so the test is on the wide value and
// what travels on is the rounded one, and the two are written apart here for
// that reason. `test ah,0x41` with `jne` leaves only "greater" falling
// through, so anything not strictly above zero, a NaN included, sends a plain
// zero out instead. The cap is `test ah,0x5` with `jp`: the branch that
// replaces is the one where the cap is ordered-less than the number, which is
// what `cap < rounded` says in C++.
//
// b itself is read more than once and the original never rounds it between
// uses -- `fld st(0)`, `fmulp`, `fld st(0)`, `fadd st,st(1)` all work on the
// register -- so the square and its double are named `long double` here.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* SkyProfileTexture(void* baseline, unsigned nameAddress) {
    if (!ProfileTexturesActive()) return baseline;
    // Track publication uses these exact names (0x006d1cf0); a missing
    // baseline record cannot supply the requested key to a record-only lookup.
    return ResolveProfileTexture(str::Hash(reinterpret_cast<const char*>(nameAddress)),baseline);
}

inline long double Wide(float value) { return value; }

// One `fst` of the original into four bytes. Naming a local `float` does not
// narrow at -O3 when the expression is made of floats; the volatile slot does.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The four bytes at an address read as a word, where the same four bytes are
// also read as a float nearby.
inline unsigned LoadWordAt(unsigned address) {
    unsigned value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

// Slot 0xD0 and slot 0x88 of the device's own table: three words pushed and
// nothing cleaned up afterwards, so the callee takes them, and the device
// travels as the first of them rather than in ecx.
// Slot 0x78 takes the running total as the four bytes it is stored in.

constexpr auto kFirstSource = NFS_DATA_LOCATION(bss_009829F0);
constexpr auto kSecondSource = NFS_DATA_LOCATION(bss_009829F4);
constexpr auto kThirdSource = NFS_DATA_LOCATION(bss_009829F8);
constexpr auto kEntryOwner = NFS_DATA_LOCATION(bss_00982A20);
constexpr auto kEntryTable = NFS_DATA_LOCATION(bss_00919648);

constexpr auto kStampSource = NFS_DATA_LOCATION(data_008F8310);
constexpr auto kStamp = NFS_DATA_LOCATION(bss_0098854C);
constexpr auto kTotal = NFS_DATA_LOCATION(bss_00988548);
constexpr auto kRateScaleA = NFS_DATA_LOCATION(sharedGeneralHalf);
constexpr auto kRateScaleB = NFS_DATA_LOCATION(bss_00925970);
constexpr auto kRateScaleC = NFS_DATA_LOCATION(rdata_008ADFDC);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // 0.0f
constexpr auto kFallback = NFS_DATA_LOCATION(earlySharedFloat0p1);
constexpr auto kFactor = NFS_DATA_LOCATION(rdata_008AF2B8);
constexpr auto kFirstCap = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
constexpr auto kOtherCap = NFS_DATA_LOCATION(sharedFloat0p8);

}  // namespace

void NFS_THISCALL Sub_6c60f0(void* self) {
    auto* const obj = static_cast<LightShaderState*>(self);
    void* const firstSource = SkyProfileTexture(
        Global<void*>(NFS_LOCATION_ADDRESS(kFirstSource)),NFS_AT(rdata_008AF9DC));
    if (firstSource != nullptr) {
        void* const source = At<void*>(At<void*>(firstSource, 0x00), 0x18);
        void* const device = obj->material;
        void* const target = At<void*>(obj->parameters, 0xe0c);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target),
                                                               source);
    }

    void* const secondSource = SkyProfileTexture(
        Global<void*>(NFS_LOCATION_ADDRESS(kSecondSource)),NFS_AT(rdata_008AF9C8));
    if (secondSource != nullptr) {
        void* const source = At<void*>(At<void*>(secondSource, 0x00), 0x18);
        void* const device = obj->material;
        void* const target = At<void*>(obj->parameters, 0xe34);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target),
                                                               source);
    }

    void* const thirdSource = SkyProfileTexture(
        Global<void*>(NFS_LOCATION_ADDRESS(kThirdSource)),NFS_AT(rdata_008AF9B4));
    if (thirdSource != nullptr) {
        void* const source = At<void*>(At<void*>(thirdSource, 0x00), 0x18);
        void* const device = obj->material;
        void* const target = At<void*>(obj->parameters, 0xe5c);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target),
                                                               source);
    }

    const unsigned stamp = Global<unsigned>(NFS_LOCATION_ADDRESS(kStampSource));
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kStamp)) != stamp) {
        const auto* const rate = reinterpret_cast<const float*>(CurrentSkyLightingState());
        const long double step = Wide(*rate) *
                                 Global<const float>(NFS_LOCATION_ADDRESS(kRateScaleA)) *
                                 Global<const float>(NFS_LOCATION_ADDRESS(kRateScaleB)) *
                                 Global<const float>(NFS_LOCATION_ADDRESS(kRateScaleC));
        Global<unsigned>(NFS_LOCATION_ADDRESS(kStamp)) = stamp;
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kTotal),
                           Narrow(step + Global<const float>(NFS_LOCATION_ADDRESS(kTotal))));
    }

    {
        void* const device = obj->material;
        void* const target = At<void*>(obj->parameters, 0x1b4);
        ::nfs::platform::render::MaterialSetFloatWords(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target), LoadWordAt(NFS_LOCATION_ADDRESS(kTotal)));
    }

    if (xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360) {
        // ASI10039a6f..10039a82 redirects 006c61c1 to 1002e780:
        // SetSkyDiffuseScale (1002e790) replaces the remaining PC weather path.
        // MAXSS chooses the 0.12 operand for an unordered sky value, too.
        const float reading = At<float>(CurrentSkyLightingState(), 0x160);
        const float b = reading > 0.12f ? reading : 0.12f;
        const float squared = Narrow(Wide(b) * b);
        const float scaled = Narrow(Wide(b) * 0x1.aaaaaap+1f);
        const float doubled = Narrow(Wide(squared) + squared);
        const auto clamp = [](float value, float cap) {
            return value >= 0.0f ? (value <= cap ? value : cap) : 0.0f;
        };
        const float cloud[4] = {
            clamp(scaled, 1.0f), clamp(doubled, 0.8f), clamp(squared, 0.8f), 0.0f};
        auto* const target = At<::nfs::platform::render::MaterialParameter*>(obj->parameters, 0xe84);
        ::nfs::platform::render::MaterialSetVector(obj->material, target, cloud);
        return;
    }

    void* const owner = Global<void*>(NFS_LOCATION_ADDRESS(kEntryOwner));
    if (owner == nullptr) {
        return;
    }

    void* const entry = *reinterpret_cast<void**>(
        NFS_LOCATION_ADDRESS(kEntryTable) + static_cast<unsigned>(At<int>(owner, 0x04) * 0x70));

    const float reading = At<float>(entry, 0x290);
    const float chosen = (reading == Global<const float>(NFS_LOCATION_ADDRESS(kZero)))
                             ? Global<const float>(NFS_LOCATION_ADDRESS(kFallback))
                             : reading;
    const float b = (::nfs::render::SceneBlendOverride() >= Global<const float>(NFS_LOCATION_ADDRESS(kZero)))
                        ? ::nfs::render::SceneBlendOverride()
                        : chosen;

    float triple[3];

    const long double scaled = Wide(Global<const float>(NFS_LOCATION_ADDRESS(kFactor))) * b;
    const float scaledRounded = Narrow(scaled);
    if (scaled > Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        const float cap = Global<const float>(NFS_LOCATION_ADDRESS(kFirstCap));
        triple[0] = (cap < scaledRounded) ? cap : scaledRounded;
    } else {
        triple[0] = Global<const float>(NFS_LOCATION_ADDRESS(kZero));
    }

    const long double squared = Wide(b) * b;
    const long double doubled = squared + squared;
    const float doubledRounded = Narrow(doubled);
    if (doubled > Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        const float cap = Global<const float>(NFS_LOCATION_ADDRESS(kOtherCap));
        triple[1] = (cap < doubledRounded) ? cap : doubledRounded;
    } else {
        triple[1] = Global<const float>(NFS_LOCATION_ADDRESS(kZero));
    }

    const float squaredRounded = Narrow(squared);
    if (squared > Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        const float cap = Global<const float>(NFS_LOCATION_ADDRESS(kOtherCap));
        triple[2] = (cap < squaredRounded) ? cap : squaredRounded;
    } else {
        triple[2] = Global<const float>(NFS_LOCATION_ADDRESS(kZero));
    }

    void* const device = obj->material;
    void* const target = At<void*>(obj->parameters, 0xe84);
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(device),static_cast<::nfs::platform::render::MaterialParameter*>(target), triple);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c60f0, nfs::render::Sub_6c60f0);
NFS_DIAGNOSTIC_CODE(0x006c60f0, nfs::render::Sub_6c60f0);
