#include "game/math/scalar/fixed_point16_scale.h"
#include "game/nis/nisactivity.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/anim/world_scene/animation_origin.h"

#include <cstring>

#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"
#include "game/nis/original_data/objects.h"

namespace nfs::str {
unsigned Length(const char*);
char* CopyBounded(char*, const char*, int);
}
namespace nfs::nis {
namespace {
using AliasWord = unsigned __attribute__((may_alias));

void SetName(char* destination, const char* source) {
    const char* text = source;
    // Capture before clearing even when destination aliases the caller's cell.
    asm volatile("" : "+r"(text) :: "memory");
    destination[0] = '\0';
    if (text != nullptr && static_cast<int>(str::Length(text)) > 0)
        str::CopyBounded(destination, text, 0x40);
}
}  // namespace

void NISActivity::SetSceneName(const char* name) { SetName(sceneName, name); }
void NISActivity::SetSecondarySceneName(const char* name) {
    SetName(secondarySceneName, name);
}
void* NISActivity::GetSceneOrFallback() {
    void* const cached = scene;
    if (cached != nullptr) return cached;
    // The scene interface lives at +0x48; its fallback receives that face.
    void* const face = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x48u);
    using Fallback = void* NFS_THISCALL(void*);
    const unsigned table = *static_cast<volatile unsigned*>(face);
    auto* const fallback = *reinterpret_cast<Fallback* volatile*>(table + 0x4cu);
    return fallback(face);
}
void NISActivity::SetStartLocation(const float* position, float angle) {
    unsigned bits;
    std::memcpy(&bits, &angle, sizeof(bits));
    volatile unsigned actualAngle = bits;
    SetStartLocationArgument(position, actualAngle);
}
void NISActivity::SetStartLocationArgument(const float* position,
                                          const volatile unsigned& angle) {
    const auto* const source = reinterpret_cast<const volatile AliasWord*>(position);
    // Each native word is loaded immediately before its store, including aliases.
    startPositionWords[0] = source[0];
    startPositionWords[1] = source[1];
    startPositionWords[2] = source[2];

    long double scaledAngle;
    const float* const scale = reinterpret_cast<const float*>(::nfs::math::FixedPoint16ScaleAddress());
    // Preserve the two x87 input loads, the raw Z move, and both late reads
    // of the caller's angle cell. Only the final angle conversion is integral.
    asm volatile("flds (%1)\n\tmovl (%2),%%edx\n\tfchs\n\t"
                 "flds 4(%1)\n\tmovl 8(%1),%%eax\n\tfxch %%st(1)\n\t"
                 "fstps 4(%3)\n\tmovl %%eax,(%3)\n\tfstps 8(%3)\n\t"
                 "movl %%edx,16(%3)\n\tflds (%2)\n\tfmuls %4\n\tfstpt %0"
                 : "=m"(scaledAngle)
                 : "r"(position), "r"(&angle), "r"(renderPosition), "m"(*scale)
                 : "eax", "edx", "st", "st(1)", "memory");
    const int tag = math::IntegerConversion::ToInt32(scaledAngle);
    anim::AnimationOrigin::SetPosition(
        *reinterpret_cast<const anim::AnimationOriginPosition*>(renderPosition),
        static_cast<unsigned short>(tag));
}

void NISActivity::UnloadIfPlaying() {
    if (sceneState != 5u) return;
    Unload();
    sceneState = 1u;
}

void NISActivity::Unload() {
    auto& state = *static_cast<volatile NISActivity*>(this);
    void* const held = state.field_3b8;
    if (held != nullptr) {
        using Release = void NFS_THISCALL(void*);
        const unsigned table = *static_cast<volatile unsigned*>(held);
        auto* const release = *reinterpret_cast<Release* volatile*>(table + 4u);
        release(held);
        state.field_3b8 = nullptr;
    }
    auto* const player = (&::nfs::anim::WorldAnimationPlayer());
    const unsigned playing = state.field_3a0;
    if (playing != 0u) {
        player->Stop(playing, 1u);
        state.field_3a0 = 0u;
    }
    const unsigned loaded = state.loadedScene;
    if (loaded != 0u) {
        player->Unload(loaded);
    }
}
}  // namespace nfs::nis
