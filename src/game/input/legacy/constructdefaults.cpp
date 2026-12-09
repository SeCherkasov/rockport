#include "game/camera/motion/camera_impact_shake.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00659850. Defaults. +0x0C is left alone, which is why the five zeroes are
// written out one by one rather than as a run.
void* NFS_THISCALL ConstructDefaults_659850(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0x3f800000u;
    At<unsigned>(self, 0x1c) = 0x413be1e5u;
    return self;
}

}  // namespace nfs::input

NFS_BIND_CODE(0x00659850, nfs::input::ConstructDefaults_659850);
NFS_DIAGNOSTIC_CODE(0x00659850, nfs::input::ConstructDefaults_659850);

namespace nfs::input {

namespace {
void NFS_THISCALL InitializeDefaultInputRecord(void* storage) {
    ConstructDefaults_659850(storage);
}

void NFS_THISCALL DestroyDefaultInputRecord(void*) {}

void DestroyDefaultInputRecords() {
    ::nfs::array::DestroyElements(
        &camera::CameraImpactShakeBank::At(0), sizeof(camera::CameraImpactShakeSlot),
        camera::kImpactShakeSlotCount,
        DestroyDefaultInputRecord);
}
}  // namespace

// Native startup slot 0x00886EB0 constructs the array before registering cleanup.
int InitializeDefaultInputRecords() {
    ::nfs::array::ConstructElements(
        &camera::CameraImpactShakeBank::At(0), sizeof(camera::CameraImpactShakeSlot),
        camera::kImpactShakeSlotCount,
        InitializeDefaultInputRecord, DestroyDefaultInputRecord);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyDefaultInputRecords);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x00886eb0, nfs::input::InitializeDefaultInputRecords);
NFS_DIAGNOSTIC_CODE(0x00886eb0, nfs::input::InitializeDefaultInputRecords);
