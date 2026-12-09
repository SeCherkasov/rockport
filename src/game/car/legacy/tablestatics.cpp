#include "game/car/suspension/drift_parameter_graph.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008885D0, 21 bytes. The pair at 0x00938210 = {0x00938364, 7}, stored
// directly. Cdecl, bare `ret`.
void Initialise_8885d0() {
    auto& graph = DriftDampingCurve();
    graph.points = DriftDampingCurvePoints();
    graph.count = 7;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x008885d0, nfs::car::Initialise_8885d0);
NFS_DIAGNOSTIC_CODE(0x008885d0, nfs::car::Initialise_8885d0);
