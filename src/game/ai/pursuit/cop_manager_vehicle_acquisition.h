#pragma once

#include "game/ai/pursuit/cop_manager_interfaces.h"

namespace nfs::ai { class AICopManager; }
namespace nfs::ai::cop {
// Borrowed operation state, not a new game object or persistent allocation.
struct AcquisitionSearch { const char* name; void** current; void** end; };
struct AcquisitionRequest {
    unsigned toward[3];
    unsigned at[3];
    unsigned message[6];
    VehicleCreationRequest vehicle;
    unsigned capturedType;
    unsigned factoryKey;
};
static_assert(offsetof(AcquisitionSearch, current) == 4);
static_assert(offsetof(AcquisitionRequest, message) == 0x18);
static_assert(offsetof(AcquisitionRequest, vehicle) == 0x30);
static_assert(offsetof(AcquisitionRequest, capturedType) == 0x60);

// Only the callbacks observed by this acquisition operation are exposed here.
using AcquisitionFlag = unsigned NFS_THISCALL(void*);
struct AcquisitionVehicleTable {
    void* unk_0[13]; Handle* handle;
    void* unk_38[5]; Name* name;
    void* unk_50[3]; AcquisitionFlag* busy;
    void* unk_60[10]; AcquisitionFlag* active;
    void* unk_8c[8]; Object* ai;
};
static_assert(offsetof(AcquisitionVehicleTable, handle) == 0x34);
static_assert(offsetof(AcquisitionVehicleTable, name) == 0x4c);
static_assert(offsetof(AcquisitionVehicleTable, busy) == 0x5c);
static_assert(offsetof(AcquisitionVehicleTable, active) == 0x88);
static_assert(offsetof(AcquisitionVehicleTable, ai) == 0xac);

class VehicleAcquisition {
public:
    VehicleAcquisition(AICopManager& owner, volatile unsigned& nameCell)
        : manager(owner), actualName(nameCell) {}
    void* Run();
private:
    void* FindCached();
    void* CreateVehicle();
    void* AdoptAndNotify(void* vehicle);
    AICopManager& manager;
    volatile unsigned& actualName;
    AcquisitionSearch search;
    AcquisitionRequest request;
};
}  // namespace nfs::ai::cop
