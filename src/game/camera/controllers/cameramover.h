#pragma once

#include "core/original.h"
#include "game/world/legacy/wworldpos.h"

#include <cstddef>
#include <cstdint>

namespace nfs::render { struct SceneView; }
namespace nfs::world { struct WCollider; }

namespace nfs::camera {

struct tCubic3D;

// CameraMover's native prefix, through the last word initialized by 470890.
// Derived movers have additional storage. The old field aliases remain for
// existing consumers; the four lifecycle entries below own the named view.
struct __attribute__((may_alias)) CameraMover {
    union { volatile std::uintptr_t table; std::uintptr_t field_0; };
    unsigned char unknown04[8];
    volatile unsigned kind;
    volatile unsigned recordIndex;
    union { volatile unsigned active; int field_14; };
    union { render::SceneView* volatile view; void* field_18; };
    union { void* volatile target; void* field_1c; };
    union { volatile unsigned savedTargetWord; unsigned field_20; };
    world::WCollider* volatile collider;
    world::WWorldPos worldPosition;
    volatile unsigned unknown64;
    unsigned field_68;
    unsigned field_6c;
    unsigned field_70;
    unsigned field_74;
    unsigned field_78;

    CameraMover* Construct(const volatile unsigned& actualRecord,
                          const volatile unsigned& actualKind);
    void Destroy();
    void AcquireView();
    void ReleaseView();

    unsigned AnchorId();
    void SeedEyeCubic(tCubic3D* const volatile& actualCubic,
                      const void* const volatile& actualMatrix,
                      const float* const volatile& actualOffset);
    void SeedLookCubic(tCubic3D* const volatile& actualCubic,
                       const void* const volatile& actualMatrix,
                       const float* const volatile& actualOffset);

private:
    enum class CubicChannel { Eye, Look };
    void SeedCubic(CubicChannel channel,
                   tCubic3D* const volatile& actualCubic,
                   const void* const volatile& actualMatrix,
                   const float* const volatile& actualOffset);
    void InitializeResources();
    unsigned ReleaseCollider();
    void StoreStateAndDetach(unsigned saved);
};

#if defined(__i386__)
static_assert(offsetof(CameraMover, table) == 0);
static_assert(offsetof(CameraMover, field_0) == 0);
static_assert(offsetof(CameraMover, kind) == 0xc);
static_assert(offsetof(CameraMover, recordIndex) == 0x10);
static_assert(offsetof(CameraMover, active) == 0x14);
static_assert(offsetof(CameraMover, field_14) == 0x14);
static_assert(offsetof(CameraMover, view) == 0x18);
static_assert(offsetof(CameraMover, field_18) == 0x18);
static_assert(offsetof(CameraMover, target) == 0x1c);
static_assert(offsetof(CameraMover, field_1c) == 0x1c);
static_assert(offsetof(CameraMover, savedTargetWord) == 0x20);
static_assert(offsetof(CameraMover, field_20) == 0x20);
static_assert(offsetof(CameraMover, collider) == 0x24);
static_assert(offsetof(CameraMover, worldPosition) == 0x28);
static_assert(offsetof(CameraMover, unknown64) == 0x64);
static_assert(offsetof(CameraMover, field_68) == 0x68);
static_assert(offsetof(CameraMover, field_6c) == 0x6c);
static_assert(offsetof(CameraMover, field_70) == 0x70);
static_assert(offsetof(CameraMover, field_74) == 0x74);
static_assert(offsetof(CameraMover, field_78) == 0x78);
#endif

// The constructor reads both original cells only after its two resource calls.
// Keep the legacy ABI names while existing derived owners use these entries.
void* __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL Construct_470890(void*, unsigned recordIndex, unsigned kind);
void NFS_THISCALL Destroy_470a10(void*);
void NFS_THISCALL Enter_468800(void*);
void NFS_THISCALL Leave_468840(void*);

unsigned NFS_THISCALL GetAnchorID_468bc0(void* self);
void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL SeedEyeCubic_468c50(void* self, tCubic3D* cubic,
                                const void* matrix, const float* offset);
void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL SeedLookCubic_468d30(void* self, tCubic3D* cubic,
                                 const void* matrix, const float* offset);

}  // namespace nfs::camera
