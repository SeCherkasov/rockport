#include "game/sim/dispatcher.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::sim {
void* NFS_THISCALL Construct_6fc330(void* self) { return SimulationDispatcher::Initialize(self); }
void NFS_THISCALL Destroy_6f8ce0(void* self) { static_cast<SimulationDispatcher*>(self)->Destroy(); }
void NFS_THISCALL CDispatcher_RemoveListener(void* self, unsigned listener, unsigned source) {
    static_cast<SimulationDispatcher*>(self)->RemoveListener(listener, source);
}
namespace detail {
void AddListener(SimulationDispatcher* self, const ListenerArguments* arguments) {
    self->AddListenerArguments(*arguments);
}
void Notify(SimulationDispatcher* self, const NotificationArguments* arguments) {
    self->NotifyArguments(*arguments);
}
void ForgetSource(SimulationDispatcher* self, const unsigned* source) {
    self->ForgetSourceArgument(*source);
}
void RemoveObjectListener(const unsigned* listener, void* object) {
    SimulationDispatcher::RemoveObjectListenerArgument(*listener, object);
}
}
// Late argument reads refer to the caller's physical cells across callbacks.
__attribute__((naked)) void NFS_THISCALL AddListener_6fbda0(void*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $12" :: "i"(&detail::AddListener));
}
__attribute__((naked)) void NFS_THISCALL Notify_6f7f70(void*, unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $8" :: "i"(&detail::Notify));
}
__attribute__((naked)) void NFS_THISCALL Forget_6f8050(void*, unsigned) {
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tret $4" :: "i"(&detail::ForgetSource));
}
__attribute__((naked)) void RemoveListener_6f8150(unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush 8(%%esp)\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret" :: "i"(&detail::RemoveObjectListener));
}
void Post_6f81c0(void* event) { SimulationDispatcher::Publish(event); }
void ForgetDispatcherSource(unsigned source) { SimulationDispatcher::Current()->ForgetSource(source); }
void AddDispatcherListener(unsigned listener, unsigned source, unsigned name) {
    SimulationDispatcher::Current()->AddListener(listener, source, name);
}
}
NFS_BIND_CODE(0x006fc330, nfs::sim::Construct_6fc330);
NFS_DIAGNOSTIC_CODE(0x006fc330, nfs::sim::Construct_6fc330);
NFS_BIND_CODE(0x006f8ce0, nfs::sim::Destroy_6f8ce0);
NFS_DIAGNOSTIC_CODE(0x006f8ce0, nfs::sim::Destroy_6f8ce0);
NFS_BIND_CODE(0x006fbda0, nfs::sim::AddListener_6fbda0);
NFS_DIAGNOSTIC_CODE(0x006fbda0, nfs::sim::AddListener_6fbda0);
NFS_BIND_CODE(0x006f7f70, nfs::sim::Notify_6f7f70);
NFS_DIAGNOSTIC_CODE(0x006f7f70, nfs::sim::Notify_6f7f70);
NFS_BIND_CODE(0x006f7fe0, nfs::sim::CDispatcher_RemoveListener);
NFS_DIAGNOSTIC_CODE(0x006f7fe0, nfs::sim::CDispatcher_RemoveListener);
NFS_BIND_CODE(0x006f8050, nfs::sim::Forget_6f8050);
NFS_DIAGNOSTIC_CODE(0x006f8050, nfs::sim::Forget_6f8050);
NFS_BIND_CODE(0x006f8150, nfs::sim::RemoveListener_6f8150);
NFS_DIAGNOSTIC_CODE(0x006f8150, nfs::sim::RemoveListener_6f8150);
NFS_BIND_CODE(0x006f81c0, nfs::sim::Post_6f81c0);
NFS_DIAGNOSTIC_CODE(0x006f81c0, nfs::sim::Post_6f81c0);
NFS_BIND_CODE(0x006f81a0, nfs::sim::ForgetDispatcherSource);
NFS_DIAGNOSTIC_CODE(0x006f81a0, nfs::sim::ForgetDispatcherSource);
NFS_BIND_CODE(0x006fbe80, nfs::sim::AddDispatcherListener);
NFS_DIAGNOSTIC_CODE(0x006fbe80, nfs::sim::AddDispatcherListener);
