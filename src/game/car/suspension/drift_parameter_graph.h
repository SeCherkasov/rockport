#pragma once

#include "game/math/curves/parameter_graph.h"

namespace nfs::car {

using DriftDampingPoints = math::ParameterGraphPoint[7];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DriftDampingPoints driftDampingPoints __asm__("driftDampingPoints");
extern math::ParameterGraph driftDampingGraph __asm__("driftDampingGraph");
#endif

inline DriftDampingPoints& DriftDampingCurvePoints() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<DriftDampingPoints*>(0x00938364u);
#else
    return driftDampingPoints;
#endif
}

inline math::ParameterGraph& DriftDampingCurve() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<math::ParameterGraph*>(0x00938210u);
#else
    return driftDampingGraph;
#endif
}

}  // namespace nfs::car
