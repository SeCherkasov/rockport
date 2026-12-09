#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/nis/nisactivity.h"
#include "game/anim/world_scene/animation_origin.h"

#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
void* eMulVector3(void*, const void*, const void*);
}
namespace nfs::sweep06 {
void Shuffle_45ecf0(void*, void*, void*);
}
namespace nfs::nis {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
}

void NISActivity::SetStartLocationInRenderCoords(const float* position, unsigned angle) {
    volatile unsigned actualAngle = angle;
    volatile unsigned positionWord = reinterpret_cast<unsigned>(position);
    SetRenderStartLocationArgument(position, actualAngle, positionWord);
}
void NISActivity::SetRenderStartLocationArgument(
    const float* position, const volatile unsigned& angle,
    volatile unsigned& positionWord) {
    unsigned capturedAngle;
    const float* const scale = reinterpret_cast<const float*>(NFS_AT(sharedFixed16Unit));
    // renderPosition+0xbc is startPosition. Preserve input reads across aliases:
    // the caller's angle is captured between the first and second render stores.
    // Native code reuses the caller's position word for the integer angle.
    asm volatile("flds 4(%2)\n\tmovl (%2),%%eax\n\tflds 8(%2)\n\t"
                 "movl %%eax,(%4)\n\tmovl (%3),%%edx\n\tfxch %%st(1)\n\t"
                 "fstps 4(%4)\n\tmovzwl %%dx,%%eax\n\tfstps 8(%4)\n\t"
                 "movl %%eax,%1\n\tflds 8(%2)\n\tmovl %%edx,%0\n\t"
                 "flds (%2)\n\tflds 4(%2)\n\tfchs\n\tfstps 0xbc(%4)\n\t"
                 "fxch %%st(1)\n\tfstps 0xc0(%4)\n\tfstps 0xc4(%4)\n\t"
                 "fildl %1\n\tfmuls %5\n\tfstps 16(%4)"
                 : "=m"(capturedAngle), "+m"(positionWord)
                 : "r"(position), "r"(&angle), "r"(renderPosition), "m"(*scale)
                 : "eax", "edx", "st", "st(1)", "st(2)", "memory");
    using Origin = void(const void*, int);
    CodeAt<Origin>(0x00446e80u)(position, static_cast<int>(capturedAngle));
}
float* NISActivity::GetStartLocation() { return startPosition; }
bool NISActivity::GetNISStartLocation(float* out) {
    float* volatile actualOut = out;
    return GetNISStartLocationArgument(actualOut);
}
bool NISActivity::GetNISStartLocationArgument(float* const volatile& out) {
    const unsigned loaded = loadedScene;
    if (loaded == 0u) return false;
    using Camera = void* NFS_THISCALL(void*, unsigned, unsigned);
    void* const data = CodeAt<Camera>(0x0047b3f0u)(
        reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), loaded, cameraTrack);
    if (data == nullptr) return false;
    const unsigned char kind = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(data) + 4u);
    alignas(16) float eye[4] = {};
    using Eye = void NFS_THISCALL(void*, unsigned, float*);
    if (kind == 1u) {
        CodeAt<Eye>(0x0047edb0u)(data, 0u, eye);
    } else if (kind == 3u) {
        alignas(16) float local[4] = {};
        alignas(16) float first[16], second[16], product[16];
        CodeAt<Eye>(0x0047edb0u)(data, 0u, local);
        anim::AnimationOrigin::GetInitialMatrices(first, second, 1u);
        sweep06::Shuffle_45ecf0(product, second, first);
        math::eMulVector3(eye, product, local);
    } else {
        return false;
    }
    float* const result = out;
    // Y is converted by x87; Z and X are moved as bits before any output store.
    asm volatile("flds 4(%1)\n\tmovl 8(%1),%%ecx\n\tfchs\n\t"
                 "movl (%1),%%edx\n\tfstps (%0)\n\t"
                 "movl %%ecx,4(%0)\n\tmovl %%edx,8(%0)"
                 :: "r"(result), "r"(eye)
                 : "ecx", "edx", "st", "memory");
    return true;
}
float* NISActivity::GetRaceStartLocation() {
    if (useCachedStartPosition != 0u) return cachedStartPosition;
    float location[3];
    if (GetNISStartLocation(location)) {
        const auto* const words = reinterpret_cast<const volatile AliasWord*>(location);
        const unsigned x = words[0];
        const unsigned y = words[1];
        cachedStartPositionWords[0] = x;
        const unsigned z = words[2];
        cachedStartPositionWords[1] = y;
        cachedStartPositionWords[2] = z;
    } else {
        const unsigned x = startPositionWords[0];
        cachedStartPositionWords[0] = x;
        const unsigned y = startPositionWords[1];
        const unsigned z = startPositionWords[2];
        cachedStartPositionWords[1] = y;
        cachedStartPositionWords[2] = z;
    }
    return cachedStartPosition;
}
}  // namespace nfs::nis
