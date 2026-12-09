#include "game/ai/vehicles/steering_graphs.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {

constexpr float spanPoints[] = {
    0x0.0p+0f, 0x0.0p+0f,
    0x1.8000000000000p+1f, -0x1.0000000000000p+0f,
    0x1.8000000000000p+2f, -0x1.0666660000000p+1f,
    0x1.2000000000000p+3f, -0x1.c000000000000p+1f,
    0x1.8000000000000p+3f, -0x1.3c28f60000000p+2f,
    0x1.e000000000000p+3f, -0x1.88f5c20000000p+2f,
    0x1.2000000000000p+4f, -0x1.d666660000000p+2f,
    0x1.5000000000000p+4f, -0x1.11999a0000000p+3f,
    0x1.8000000000000p+4f, -0x1.2ccccc0000000p+3f,
    0x1.b000000000000p+4f, -0x1.4000000000000p+3f,
};
static_assert(sizeof(spanPoints) == 0x50);

constexpr float secondaryPoints[] = {
    -0x1.4000000000000p+4f, 0x1.9000000000000p+6f,
    -0x1.4000000000000p+3f, 0x1.4000000000000p+3f,
    -0x1.4000000000000p+2f, 0x1.c000000000000p+2f,
    -0x1.0000000000000p+1f, 0x1.8000000000000p+1f,
    0x0.0p+0f, 0x0.0p+0f,
    0x1.0000000000000p+1f, 0x0.0p+0f,
    0x1.4000000000000p+3f, -0x1.8000000000000p+1f,
    0x1.4000000000000p+4f, -0x1.4000000000000p+3f,
    0x1.e000000000000p+4f, -0x1.9000000000000p+6f,
};
static_assert(sizeof(secondaryPoints) == 0x48);

void SetPoints(volatile SteeringGraph& graph, const float* points, int count) {
    graph.points = points;
    graph.count = count;
}

}  // namespace

constinit SteeringGraph SteeringGraphs::span_{};
constinit SteeringGraph SteeringGraphs::secondary_{};

void SteeringGraphs::InitializeSpan() {
    SetPoints(span_, spanPoints, 10);
}

void SteeringGraphs::InitializeSecondary() {
    SetPoints(secondary_, secondaryPoints, 9);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x008842e0, nfs::ai::SteeringGraphs::InitializeSpan);
NFS_DIAGNOSTIC_CODE(0x008842e0, nfs::ai::SteeringGraphs::InitializeSpan);
NFS_BIND_CODE(0x00884300, nfs::ai::SteeringGraphs::InitializeSecondary);
NFS_DIAGNOSTIC_CODE(0x00884300, nfs::ai::SteeringGraphs::InitializeSecondary);
