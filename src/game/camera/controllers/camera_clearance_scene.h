#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::camera {
struct CameraClearanceShape;
struct __attribute__((may_alias)) CameraClearanceNode {
    CameraClearanceNode* volatile next;
    CameraClearanceNode* volatile previous;
    CameraClearanceShape* volatile shape;
};
struct __attribute__((may_alias)) CameraClearanceScene {
    unsigned unknown00;
    CameraClearanceNode* volatile head;
    volatile unsigned count;

    static CameraClearanceScene* Global();
    // The initializer returns the new sentinel, not the scene allocation.
    static CameraClearanceNode* CreateGlobal();
    static long double Probe(const float* const volatile& actualPoint);
};
static_assert(sizeof(CameraClearanceNode) == 12);
static_assert(sizeof(CameraClearanceScene) == 12);
static_assert(offsetof(CameraClearanceScene, head) == 4);

struct __attribute__((may_alias)) CameraClearanceShape {
    void* const* volatile table;
    void WriteTransform(float* result);
    void WriteExtents(float* result);
};

// A query owns its aligned transform/surface scratch. Shape and point remain
// held across providers; the global ring boundary is read again after each.
class CameraClearanceQuery {
public:
    explicit CameraClearanceQuery(const float* point) : point_(point) {}
    long double Run(CameraClearanceNode* first);
private:
    void CaptureShape(CameraClearanceShape& shape);
    void MeasureSeparation();
    bool IntersectsBounds();
    bool ProjectSurface();
    long double WorldClearance();

    const float* point_;
    alignas(16) float raw_[16], placed_[16], inverse_[16];
    alignas(16) float extent_[4], local_[4], world_[4];
    float across_, along_, flat_, rise_;
    float widthSquared_, depthSquared_, height_, reach_;
};
CameraClearanceNode* CreateCameraClearanceScene();
__attribute__((naked,noipa))
long double NFS_THISCALL ProbeCameraVerticalClearance(void*, const float*,
                                                     unsigned, unsigned);
} // namespace nfs::camera
