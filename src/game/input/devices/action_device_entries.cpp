#include "game/input/devices/action_device.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

// Binding interface slot 0xc tail-dispatches the pause table's slot 0x4.
__attribute__((naked, noipa))
void NFS_THISCALL DispatchBindingPause(ActionDeviceInterface*) {
    asm volatile("movl (%%ecx),%%eax\n\tjmp *0x4(%%eax)" ::: "eax", "memory");
    __builtin_unreachable();
}

void* NFS_THISCALL Construct_634b50(void* self, unsigned channel) {
    static_cast<ActionDevice*>(self)->Initialize(channel);
    return self;
}

void NFS_THISCALL Destruct_634d00(void* self) {
    static_cast<ActionDevice*>(self)->Destroy();
}

void* CreateActionDevice_63cd10(unsigned channel) {
    return ActionDevice::Create(channel);
}

void NFS_THISCALL Update_6349b0(void* self) {
    static_cast<ActionDevice*>(self)->Update();
}

void NFS_THISCALL ResetInputMapping_63f850(void* self) {
    static_cast<ActionDevice*>(self)->ResetActions();
}

}  // namespace nfs::input

namespace nfs::init {

void NFS_THISCALL Poll_634900(void* self) {
    static_cast<::nfs::input::ActionDevice*>(self)->PollBindingCapture();
}

void NFS_THISCALL AssignBinding_6285f0(
    void* self, const void* context, const unsigned* value) {
    static_cast<::nfs::input::ActionDevice*>(self)->AssignBinding(
        context, *reinterpret_cast<const ::nfs::input::Binding*>(value));
}

unsigned char NFS_THISCALL ClassifyReadings_634490(void* self, void* request) {
    return static_cast<::nfs::input::ActionDevice*>(self)->CaptureDeviceReading(request);
}

bool NFS_THISCALL Assign_634460(void* self, void* request) {
    return static_cast<::nfs::input::ActionDevice*>(self)->AssignButton(request);
}

unsigned char NFS_THISCALL Ready_634cc0(void* self) {
    return static_cast<::nfs::input::ActionDevice*>(self)->FeedbackReady();
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00628880, nfs::input::DispatchBindingPause);
NFS_DIAGNOSTIC_CODE(0x00628880, nfs::input::DispatchBindingPause);
NFS_BIND_CODE(0x00634b50, nfs::input::Construct_634b50);
NFS_DIAGNOSTIC_CODE(0x00634b50, nfs::input::Construct_634b50);
NFS_BIND_CODE(0x00634d00, nfs::input::Destruct_634d00);
NFS_DIAGNOSTIC_CODE(0x00634d00, nfs::input::Destruct_634d00);
NFS_BIND_CODE(0x0063f9a0, nfs::input::ActionDevice::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0063f9a0, nfs::input::ActionDevice::DeleteEntry);
NFS_BIND_CODE(0x00634cf0, nfs::input::ActionDevice::DeleteBindingInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x00634cf0, nfs::input::ActionDevice::DeleteBindingInterfaceEntry);
NFS_BIND_CODE(0x0063cd10, nfs::input::CreateActionDevice_63cd10);
NFS_DIAGNOSTIC_CODE(0x0063cd10, nfs::input::CreateActionDevice_63cd10);
NFS_BIND_CODE(0x006349b0, nfs::input::Update_6349b0);
NFS_DIAGNOSTIC_CODE(0x006349b0, nfs::input::Update_6349b0);
NFS_BIND_CODE(0x0063f850, nfs::input::ResetInputMapping_63f850);
NFS_DIAGNOSTIC_CODE(0x0063f850, nfs::input::ResetInputMapping_63f850);
NFS_BIND_CODE(0x00634900, nfs::init::Poll_634900);
NFS_DIAGNOSTIC_CODE(0x00634900, nfs::init::Poll_634900);
NFS_BIND_CODE(0x006285f0, nfs::init::AssignBinding_6285f0);
NFS_DIAGNOSTIC_CODE(0x006285f0, nfs::init::AssignBinding_6285f0);
NFS_BIND_CODE(0x00634490, nfs::init::ClassifyReadings_634490);
NFS_DIAGNOSTIC_CODE(0x00634490, nfs::init::ClassifyReadings_634490);
NFS_BIND_CODE(0x00634460, nfs::init::Assign_634460);
NFS_DIAGNOSTIC_CODE(0x00634460, nfs::init::Assign_634460);
NFS_BIND_CODE(0x00634cc0, nfs::init::Ready_634cc0);
NFS_DIAGNOSTIC_CODE(0x00634cc0, nfs::init::Ready_634cc0);
