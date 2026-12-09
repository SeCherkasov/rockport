#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_ground_reference.h"
#include "game/camera/original_data/objects.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct CameraReferenceTarget;
struct CameraReferenceCallbacks {
    unsigned char unk_00[0xc];
    bool NFS_THISCALL (*ready)(CameraReferenceTarget*);
    unsigned char unk_10[0x20];
    unsigned char* NFS_THISCALL (*body)(CameraReferenceTarget*);
};
struct __attribute__((may_alias)) CameraReferenceTarget {
    const CameraReferenceCallbacks* volatile callbacks;
};
struct CameraReferenceWorld;
struct CameraReferenceWorldCallbacks {
    unsigned char unk_00[0x48];
    CameraReferenceTarget* NFS_THISCALL (*target)(CameraReferenceWorld*);
};
struct __attribute__((may_alias)) CameraReferenceWorld {
    const CameraReferenceWorldCallbacks* volatile callbacks;
};
static_assert(offsetof(CameraReferenceCallbacks, ready) == 0xc);
static_assert(offsetof(CameraReferenceCallbacks, body) == 0x30);
static_assert(offsetof(CameraReferenceWorldCallbacks, target) == 0x48);

// One query owns the converted collision point and the F32 hit reply.
// The original camera point remains held for the post-callback miss read.
class GroundHeightQuery final {
public:
    explicit GroundHeightQuery(const float* point) : point_(point) {}
    long double Run();
private:
    void ConvertPoint();
    const float* const point_;
    float collisionPoint_[4];
    float height_ = 0.0f;
};

void GroundHeightQuery::ConvertPoint() {
    const volatile float& lift = Global<float>(NFS_AT(rdata_00894727, 0x5));
    unsigned rawX;
    // Native46E16E..46E1A2: Y is negated/rounded, Z is raised/rounded,
    // while X travels as a raw word. No transform arithmetic touches X.
    asm volatile("flds 4(%[point])\n\tmovl (%[point]),%%eax\n\t"
                 "fchs\n\tfstps %[y]\n\tflds 8(%[point])\n\t"
                 "fadds %[lift]\n\tfstps %[z]"
        : "=&a"(rawX), [y] "=m"(collisionPoint_[0]),
          [z] "=m"(collisionPoint_[1])
        : [point] "r"(point_), [lift] "m"(lift)
        : "memory", "st");
    __builtin_memcpy(collisionPoint_ + 2, &rawX, sizeof rawX);
    unsigned zero = 0;
    __builtin_memcpy(collisionPoint_ + 3, &zero, sizeof zero);
}

long double GroundHeightQuery::Run() {
    ConvertPoint();
    // The accepted stdcall3 endpoint ignores incoming ECX; its own manager
    // is built internally. The old caller's unused {0,3} is unnecessary.
    if (world::WCollisionMgr::HeightAtPoint(collisionPoint_, &height_, nullptr))
        return height_;
    // Keep this a fresh read after the collision callback, not a captured Z.
    return *reinterpret_cast<const volatile float*>(point_ + 2);
}
} // namespace

__attribute__((noipa)) long double CameraGroundReference::Query(const float* point) {
    if (Global<int>(NFS_AT(publishedGameFlow, 0x20)) != 6) return 0.0L;
    // Distinguish the held pointer from its incoming cell: callbacks can
    // change that cell, while native ESI still names the original point.
    asm volatile("" : "+r"(point) : : "memory");
    GroundHeightQuery query(point);
    return query.Run();
}

long double CameraGroundReference::HeightAbove(const float* point) const {
    const long double ground = Query(point);
    const float zero = 0.0f;
    long double answer;
    // FCOM preserves native unordered/invalid behavior, and the positive
    // path subtracts the fresh cached F32 value without narrowing ground.
    asm volatile("fcoms %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tjne 1f\n\t"
                 "fsubs %[reference]\n\tjmp 2f\n\t"
                 "1: fstp %%st(0)\n\tflds %[zero]\n\t2:"
        : "=t"(answer) : "0"(ground), [zero] "m"(zero),
          [reference] "m"(referenceHeight)
        : "eax", "cc", "memory");
    return answer;
}

void CameraGroundReference::SampleWorld() {
    referenceHeight = 0.0f;
    auto* const world = Global<CameraReferenceWorld*>(::nfs::sim::CinematicDirectorAddress());
    if (world == nullptr) return;
    CameraReferenceTarget* const target = world->callbacks->target(world);
    if (target == nullptr || !target->callbacks->ready(target)) return;
    unsigned char* const body = target->callbacks->body(target);
    referenceHeight = static_cast<float>(Query(reinterpret_cast<const float*>(body + 0x30)));
}

long double NFS_THISCALL CameraHeightAboveGround(CameraGroundReference* owner,
                                                const float* point) {
    return owner->HeightAbove(point);
}
void NFS_THISCALL SampleCameraGroundReference(CameraGroundReference* owner) {
    owner->SampleWorld();
}
} // namespace nfs::camera

NFS_BIND_CODE(0x0046e150, nfs::camera::CameraGroundReference::Query);
NFS_DIAGNOSTIC_CODE(0x0046e150, nfs::camera::CameraGroundReference::Query);
NFS_BIND_CODE(0x0046e1d0, nfs::camera::CameraHeightAboveGround);
NFS_DIAGNOSTIC_CODE(0x0046e1d0, nfs::camera::CameraHeightAboveGround);
NFS_BIND_CODE(0x0047b2b0, nfs::camera::SampleCameraGroundReference);
NFS_DIAGNOSTIC_CODE(0x0047b2b0, nfs::camera::SampleCameraGroundReference);
