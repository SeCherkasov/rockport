#include "game/ai/navigation/road_walker.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {

// The existing named search consumer retains this physical entry.
bool NFS_THISCALL FindRoads_441c80(void* self, const float* position,
                                   const float* direction, float reach,
                                   float span, unsigned node, int side) {
    return static_cast<RoadWalker*>(self)->Find(position, direction, reach,
                                                span, node, side);
}

void NFS_THISCALL road_walker_walk_all_paths(void* self, const Step* start,
                                            float reach, float span,
                                            unsigned mode) {
    static_cast<RoadWalker*>(self)->Walk(start, reach, span, mode);
}

void NFS_THISCALL road_walker_evaluate_end(void* self, void* end,
                                          unsigned char lifted) {
    static_cast<RoadWalker*>(self)->EvaluateEnd(static_cast<const Step*>(end), lifted);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00422d50, nfs::ai::road_walker_walk_all_paths);
NFS_DIAGNOSTIC_CODE(0x00422d50, nfs::ai::road_walker_walk_all_paths);
NFS_BIND_CODE(0x00415f60, nfs::ai::road_walker_evaluate_end);
NFS_DIAGNOSTIC_CODE(0x00415f60, nfs::ai::road_walker_evaluate_end);
NFS_BIND_CODE(0x00441c80, nfs::ai::FindRoads_441c80);
NFS_DIAGNOSTIC_CODE(0x00441c80, nfs::ai::FindRoads_441c80);
