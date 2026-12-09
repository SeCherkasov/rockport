#pragma once
#include "core/original.h"

namespace nfs::render {
struct ProjectedCarShadowFrame;

// One borrowed car record and its projected footprint in one view.
// Hull storage and strip allocation belong to the accepted render services.
class CarProjectedShadow final {
public:
    explicit CarProjectedShadow(void* record) : record_(record) {}
    void Draw(ProjectedCarShadowFrame&);
private:
    void ProjectCorners(ProjectedCarShadowFrame&);
    bool PrepareHull(ProjectedCarShadowFrame&);
    void SubmitInterior(ProjectedCarShadowFrame&);
    void SubmitFringe(ProjectedCarShadowFrame&);
    void* record_;
};

// Original thiscall entry, six physical words; no resources are owned here.
void NFS_THISCALL DrawCarProjectedShadow(void* record, void* view,
    const float* position, const void* matrix, void* unused, void* texture, int index);
} // namespace nfs::render
