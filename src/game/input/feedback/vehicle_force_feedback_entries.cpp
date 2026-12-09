#include "game/input/feedback/vehicle_force_feedback.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::message {

void* NFS_THISCALL Construct_6278f0(void* self, int value) {
    static_cast<input::VehicleForceFeedback*>(self)->Initialize(value);
    return self;
}

}  // namespace nfs::message

namespace nfs::init {

void NFS_THISCALL Destroy_634310(void* self) {
    static_cast<input::VehicleForceFeedback*>(self)->Destroy();
}

int NFS_THISCALL Ask_628d10(void* self, unsigned /*unused*/) {
    return static_cast<input::VehicleForceFeedback*>(self)->DevicePresentUnchecked();
}

bool NFS_THISCALL Has_628e10(void* self) {
    return static_cast<input::VehicleForceFeedback*>(self)->HasDevice();
}

int NFS_THISCALL Free_628e30(void* self) {
    return static_cast<input::VehicleForceFeedback*>(self)->CanPlayHeading();
}

void NFS_THISCALL Update_6430d0(void* self, void* source) {
    static_cast<input::VehicleForceFeedback*>(self)->Update(source);
}

}  // namespace nfs::init

namespace nfs::input {

void NFS_THISCALL ResetSlot_634df0(void* self) {
    static_cast<VehicleForceFeedback*>(self)->Reset();
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006278f0, nfs::message::Construct_6278f0);
NFS_DIAGNOSTIC_CODE(0x006278f0, nfs::message::Construct_6278f0);
NFS_BIND_CODE(0x00634310, nfs::init::Destroy_634310);
NFS_DIAGNOSTIC_CODE(0x00634310, nfs::init::Destroy_634310);
NFS_BIND_CODE(0x006342f0, nfs::input::VehicleForceFeedback::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006342f0, nfs::input::VehicleForceFeedback::DeleteEntry);
NFS_BIND_CODE(0x00628d10, nfs::init::Ask_628d10);
NFS_DIAGNOSTIC_CODE(0x00628d10, nfs::init::Ask_628d10);
NFS_BIND_CODE(0x00628e10, nfs::init::Has_628e10);
NFS_DIAGNOSTIC_CODE(0x00628e10, nfs::init::Has_628e10);
NFS_BIND_CODE(0x00628e30, nfs::init::Free_628e30);
NFS_DIAGNOSTIC_CODE(0x00628e30, nfs::init::Free_628e30);
NFS_BIND_CODE(0x00634df0, nfs::input::ResetSlot_634df0);
NFS_DIAGNOSTIC_CODE(0x00634df0, nfs::input::ResetSlot_634df0);
NFS_BIND_CODE(0x006430d0, nfs::init::Update_6430d0);
NFS_DIAGNOSTIC_CODE(0x006430d0, nfs::init::Update_6430d0);
