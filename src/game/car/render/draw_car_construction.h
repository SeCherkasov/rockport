#pragma once

#include "core/original.h"

namespace nfs::car {
struct DrawCarBuild;

// Builds the DrawCar service prefix and its derived class tables in borrowed
// storage. Resource ownership begins only after each native constructor returns.
class DrawCarConstruction {
public:
    static void* NFS_THISCALL Initialize(void* storage, void* parameters, unsigned kind);
    static void* NFS_THISCALL InitializeTraffic(void* storage, void* parameters);
    static void* NFS_THISCALL InitializeKind6(void* storage, void* parameters);
    static void* NFS_THISCALL InitializeKind3(void* storage, void* parameters);
    static void* InitializeIncoming(void* storage, void* parameters,
                                    volatile unsigned& kind);

private:
    static void Build(void* payload);
    static void ReleaseOne(void* payload);
    static void ReleaseRemaining(void* payload);
    static void InstallServiceTables(DrawCarBuild& build);
    static void InitializeHiddenParts(DrawCarBuild& build);
    static void BindInterfaces(DrawCarBuild& build);
    static void PublishService(DrawCarBuild& build);
};
}  // namespace nfs::car
