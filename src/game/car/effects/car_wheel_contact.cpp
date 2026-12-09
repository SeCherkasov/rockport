#include "game/car/effects/car_wheel_effects.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::net {
bool NFS_THISCALL ProbeEither_789c90(void*, void*, void*, void*);
}
namespace nfs::math {
long double NFS_THISCALL WWorldPos_HeightAtPoint(void*, const float*);
}

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
struct ContactPoint {
    float coordinates[3];
};
static_assert(sizeof(ContactPoint) == 12);

// 738F6B..738F92: Y/Z use FLD/FST32, while X travels as a raw word.
// All three source reads precede publication of the probe point.
void SnapshotContactPoint(const volatile unsigned* source, ContactPoint& point) {
    unsigned x;
    asm volatile(
        "flds %[y]; movl %[x],%[held]; fchs; flds %[z]; fxch %%st(1);"
        "fstps %[outY]; fstps %[outZ]; movl %[held],%[outX]"
        : [held] "=&r"(x), [outY] "=m"(point.coordinates[0]),
          [outZ] "=m"(point.coordinates[1]), [outX] "=m"(*reinterpret_cast<AliasWord*>(&point.coordinates[2]))
        : [y] "m"(source[1]), [x] "m"(source[0]), [z] "m"(source[2])
        : "st", "st(1)", "memory");
}

void PublishContactPoint(CarWheelEffects& wheel, const ContactPoint& point,
                         long double height) {
    auto* output = reinterpret_cast<volatile AliasWord*>(wheel.positionWords);
    unsigned x;
    // 739021..739036: capture X, negate the possibly callback-updated Y,
    // then publish Y, rounded height and raw X in that order.
    asm volatile(
        "fldt %[height]; flds %[y]; movl %[x],%[held]; fchs;"
        "fstps %[outY]; fstps %[outZ]; movl %[held],%[outX]"
        : [held] "=&r"(x), [outY] "=m"(output[1]),
          [outZ] "=m"(output[2]), [outX] "=m"(output[0])
        : [height] "m"(height), [y] "m"(point.coordinates[0]), [x] "m"(*reinterpret_cast<const AliasWord*>(&point.coordinates[2]))
        : "st", "st(1)", "memory");
}
unsigned char LowByte(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile unsigned char*>(&word);
}
__attribute__((noipa)) void UpdateContactIncoming(CarWheelEffects* wheel,
                                                  volatile WheelContactInput* input) {
    wheel->UpdateContact(*input);
}
}  // namespace

struct CarWheelEffects::ContactSurface {
    CarWheelEffects* wheel;
    unsigned key;
    attrib::CollectionHandle surface;
    volatile bool owned = false;
};

void* CarWheelEffects::ContactProbe() {
    // The existing world-position subobject spans several effect-facing fields.
    // Its provider owns that layout; do not construct a second object here.
    return reinterpret_cast<unsigned char*>(this) + 0x20;
}
void CarWheelEffects::BindContactSurface(void* payload) {
    auto& bind = *static_cast<ContactSurface*>(payload);
    auto* wheel = bind.wheel;
    asm volatile("" : "+r"(wheel) : : "memory");
    auto* built = static_cast<attrib::CollectionHandle*>(
        attrib::CollectionHandle::BindSurfaceOrFallback(&bind.surface, reinterpret_cast<attrib::Collection*>(bind.key)));
    bind.owned = true;
    RefreshCarWheelSurface(wheel, built);
}
void CarWheelEffects::ReleaseContactSurface(void* payload) {
    auto& bind = *static_cast<ContactSurface*>(payload);
    if (!bind.owned) return;
    bind.owned = false;
    bind.surface.Release();
}

void CarWheelEffects::UpdateContact(volatile WheelContactInput& incoming) {
    auto* wheel = this;
    asm volatile("" : "+r"(wheel) : : "memory");
    ContactPoint probe;
    SnapshotContactPoint(wheel->contactInputWords, probe);
    void* const contact = wheel->ContactProbe();
    // The accepted provider's final word is an integer flag represented by
    // its existing opaque pointer declaration; the native packet contains 1.
    net::ProbeEither_789c90(contact, incoming.collider, &probe,
                           reinterpret_cast<void*>(1u));

    const unsigned boundCollectionBits =
        reinterpret_cast<const volatile AliasWord*>(&wheel->boundSurface)[1];
    const unsigned key = wheel->surfaceKey;
    const unsigned char middle = LowByte(incoming.middleTierWord);
    const unsigned char upper = LowByte(incoming.upperTierWord);
    if (boundCollectionBits != key || wheel->middleTier != middle || wheel->upperTier != upper) {
        wheel->upperTier = upper;
        wheel->middleTier = middle;
        ContactSurface bind;
        bind.wheel = wheel;
        bind.key = key;
        platform::RunWithRuntimeCleanup(BindContactSurface, ReleaseContactSurface, &bind);
    }

    // Copy after the surface callbacks: the original probe may be borrowed.
    ContactPoint ground;
    auto* out = reinterpret_cast<AliasWord*>(&ground);
    const auto* in = reinterpret_cast<const volatile AliasWord*>(&probe);
    out[0] = in[0]; out[1] = in[1]; out[2] = in[2];
    const long double height = math::WWorldPos_HeightAtPoint(contact, ground.coordinates);
    PublishContactPoint(*wheel, ground, height);
}

__attribute__((naked)) void NFS_THISCALL UpdateCarWheelContact(
    CarWheelEffects*, void*, unsigned char, unsigned char) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [update] "i"(&UpdateContactIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00738f50, nfs::car::UpdateCarWheelContact);
NFS_DIAGNOSTIC_CODE(0x00738f50, nfs::car::UpdateCarWheelContact);
