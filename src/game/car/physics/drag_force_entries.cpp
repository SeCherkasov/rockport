#include "game/car/physics/drag_force.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::car {
float* NFS_THISCALL CalculateDragForce(float* output, const float* velocity,
    const float* coefficients, const float* projectedArea, float density) {
    DragForce* const force = reinterpret_cast<DragForce*>(output);
    force->CalculateArguments(velocity, coefficients, projectedArea, density);
    return reinterpret_cast<float*>(force);
}
}
#if defined(__i386__)
NFS_BIND_CODE(0x00696250, nfs::car::CalculateDragForce);
NFS_DIAGNOSTIC_CODE(0x00696250, nfs::car::CalculateDragForce);

#endif
