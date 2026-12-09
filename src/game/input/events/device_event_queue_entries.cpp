#include "game/input/events/device_event_queue.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void* NFS_THISCALL Construct_7f3069(void* self) {
    static_cast<DeviceEventRecord*>(self)->Initialize();
    return self;
}

void* NFS_THISCALL Rewind_7f307a(void* self) {
    return static_cast<DeviceEventQueue*>(self)->DiscardPending();
}

void* NFS_THISCALL NextEvent_7f3081(void* self) {
    return static_cast<DeviceEventQueue*>(self)->Next();
}

void NFS_THISCALL Destroy_7f310e(void* self) {
    static_cast<DeviceEventQueue*>(self)->Destroy();
}

int NFS_THISCALL Post_7f312b(void* self, const void* event) {
    return static_cast<DeviceEventQueue*>(self)->Post(
        static_cast<const DeviceEvent*>(event));
}

void* NFS_THISCALL Delete_7f31e1(void* self, unsigned flags) {
    return static_cast<DeviceEventQueue*>(self)->Delete(flags);
}

void* NFS_THISCALL Construct_7f3432(void* self) {
    static_cast<DeviceEvent*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Destroy_7f3450(void* self) {
    static_cast<DeviceEvent*>(self)->Destroy();
}

void* NFS_THISCALL Delete_7f3457(void* self, unsigned flags) {
    return static_cast<DeviceEvent*>(self)->Delete(flags);
}

}  // namespace nfs::input

namespace nfs::input {

void* NFS_THISCALL MakeRing_7f3093(void* self, int count) {
    static_cast<DeviceEventQueue*>(self)->Initialize(
        static_cast<unsigned>(count));
    return self;
}

void* NFS_THISCALL CopySettings_7f3156(void* self, const void* source) {
    return static_cast<DeviceEvent*>(self)->CopyPayload(
        static_cast<const DeviceEvent*>(source));
}

void* NFS_THISCALL DestroyRing_7f3192(void* self, int flags) {
    return static_cast<DeviceEventRecord*>(self)->DeleteStorage(flags);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f3069, nfs::input::Construct_7f3069);
NFS_DIAGNOSTIC_CODE(0x007f3069, nfs::input::Construct_7f3069);
NFS_BIND_CODE(0x007f3075, nfs::input::Destroy_7f3450);
NFS_DIAGNOSTIC_CODE(0x007f3075, nfs::input::Destroy_7f3450);
NFS_BIND_CODE(0x007f307a, nfs::input::Rewind_7f307a);
NFS_DIAGNOSTIC_CODE(0x007f307a, nfs::input::Rewind_7f307a);
NFS_BIND_CODE(0x007f3081, nfs::input::NextEvent_7f3081);
NFS_DIAGNOSTIC_CODE(0x007f3081, nfs::input::NextEvent_7f3081);
NFS_BIND_CODE(0x007f3093, nfs::input::MakeRing_7f3093);
NFS_DIAGNOSTIC_CODE(0x007f3093, nfs::input::MakeRing_7f3093);
NFS_BIND_CODE(0x007f310e, nfs::input::Destroy_7f310e);
NFS_DIAGNOSTIC_CODE(0x007f310e, nfs::input::Destroy_7f310e);
NFS_BIND_CODE(0x007f312b, nfs::input::Post_7f312b);
NFS_DIAGNOSTIC_CODE(0x007f312b, nfs::input::Post_7f312b);
NFS_BIND_CODE(0x007f3156, nfs::input::CopySettings_7f3156);
NFS_DIAGNOSTIC_CODE(0x007f3156, nfs::input::CopySettings_7f3156);
NFS_BIND_CODE(0x007f3192, nfs::input::DestroyRing_7f3192);
NFS_DIAGNOSTIC_CODE(0x007f3192, nfs::input::DestroyRing_7f3192);
NFS_BIND_CODE(0x007f31e1, nfs::input::Delete_7f31e1);
NFS_DIAGNOSTIC_CODE(0x007f31e1, nfs::input::Delete_7f31e1);
NFS_BIND_CODE(0x007f3432, nfs::input::Construct_7f3432);
NFS_DIAGNOSTIC_CODE(0x007f3432, nfs::input::Construct_7f3432);
NFS_BIND_CODE(0x007f3450, nfs::input::Destroy_7f3450);
NFS_DIAGNOSTIC_CODE(0x007f3450, nfs::input::Destroy_7f3450);
NFS_BIND_CODE(0x007f3457, nfs::input::Delete_7f3457);
NFS_DIAGNOSTIC_CODE(0x007f3457, nfs::input::Delete_7f3457);
