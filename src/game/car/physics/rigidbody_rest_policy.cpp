#include "game/car/physics/rigidbody_geometry.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "game/car/physics/articulation_binding.h"
#include "core/hook.h"
#endif
#include "game/math/legacy/rawmath.h"

namespace nfs::car {
namespace {
template <class T> const volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(object) + offset);
}
const void* State(const void* body) {
    auto* const holder = static_cast<const volatile RigidBody*>(body)->state;
    return *static_cast<RigidBodyState* const volatile*>(holder);
}
#if defined(__i386__)
void* Articulation(void* body) {
    return body == nullptr ? nullptr : static_cast<unsigned char*>(body) + 0x60;
}
#endif
using StateKind = unsigned NFS_THISCALL(void*);
}

__attribute__((force_align_arg_pointer))
bool NFS_THISCALL BodyCollisionRules::AllowsPair(const void* body, const void* other) {
    if ((At<unsigned char>(State(body), 0x1d) & 1u) == 0) return true;
    return (At<unsigned char>(State(other), 0x1d) & 1u) == 0;
}
#if defined(__i386__)
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL BodyCollisionRules::AllowsSmackablePair(void* body, void* other) {
    // The original computes other+60 before body+60, retaining both null guards.
    void* const theirs = Articulation(other);
    void* const mine = Articulation(body);
    if (ArticulationRegistry::ContainsPair(mine, theirs)) return false;
    return AllowsPair(body, other);
}
#endif

__attribute__((force_align_arg_pointer))
bool NFS_THISCALL BodyCollisionRules::CanSleep(void* body) {
    return math::WithPrecision([&]<class Real>() -> bool {
    const void* const state = State(body);
    const Real lz = At<float>(state, 0x28);
    const Real ly = At<float>(state, 0x24);
    const Real lx = At<float>(state, 0x20);
    volatile float linear = lx * lx + ly * ly + lz * lz;
    const Real az = At<float>(state, 0x38);
    const Real ay = At<float>(state, 0x34);
    const Real ax = At<float>(state, 0x30);
    volatile float angular = ax * ax + ay * ay + az * az;
    // Native stores both squared lengths to F32, then the angular root to
    // another F32 cell. The linear root remains wide through the final sum.
    volatile float spin = math::SquareRootRaw(angular);
    const Real linearRoot = math::SquareRootRaw(linear);
    const Real motion = linearRoot +
        static_cast<Real>(spin) * At<float>(state, 0x6c);
    void* const limits = static_cast<const volatile RigidBody*>(body)->collisionPolicy;
    if (!(motion < At<float>(limits, 0xf8))) return false;
    void* const part = static_cast<unsigned char*>(body) + offsetof(RigidBody, collisionTable);
    auto* const table = *static_cast<StateKind***>(part);
    return table[0x7c / 4](part) > 2u;
    });
}
#if defined(__i386__)
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL BodyCollisionRules::CanSmackableSleep(void* body) {
    if (ArticulationRegistry::IsJoined(Articulation(body))) return false;
    return CanSleep(body);
}
#endif
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x00698210, nfs::car::BodyCollisionRules::AllowsPair);
NFS_DIAGNOSTIC_CODE(0x00698210, nfs::car::BodyCollisionRules::AllowsPair);
NFS_BIND_CODE(0x0066a360, nfs::car::BodyCollisionRules::AllowsSmackablePair);
NFS_DIAGNOSTIC_CODE(0x0066a360, nfs::car::BodyCollisionRules::AllowsSmackablePair);
NFS_BIND_CODE(0x00699d60, nfs::car::BodyCollisionRules::CanSleep);
NFS_DIAGNOSTIC_CODE(0x00699d60, nfs::car::BodyCollisionRules::CanSleep);
NFS_BIND_CODE(0x0066a310, nfs::car::BodyCollisionRules::CanSmackableSleep);
NFS_DIAGNOSTIC_CODE(0x0066a310, nfs::car::BodyCollisionRules::CanSmackableSleep);
#endif
