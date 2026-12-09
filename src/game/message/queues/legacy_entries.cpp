#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::message {
void* NFS_THISCALL ActionQueue_ActionQueue(void* self, unsigned char flag) {
    return ActionQueue::Construct(self, flag);
}

int NFS_THISCALL Advance_633d90(void* self) {
    return static_cast<ActionQueue*>(self)->Advance();
}

void** NFS_THISCALL Current_633dc0(void* self, void** out) {
    *out = static_cast<ActionQueue*>(self)->GetAction();
    return out;
}

unsigned NFS_THISCALL Accept_6440b0(ActionQueue* self, const void* message) {
    return self->Accept({message});
}
void Replay_644180() { ActionQueue::Replay(); }
void NFS_THISCALL Destroy_6466b0(void* self) {
    static_cast<ActionQueue*>(self)->Destroy();
}
void* NFS_THISCALL Construct_648db0(void* self, int port, unsigned config,
                                   unsigned owner, unsigned char live) {
    return ActionQueue::Construct(self, port, config,
                                  reinterpret_cast<const void*>(owner), live);
}

void NFS_THISCALL Init_648040(void* self, int port, unsigned config) {
    static_cast<ActionQueue*>(self)->Initialize(port, config);
}

// Keep the tail-call ABI: the old entry forwards Init's volatile EAX rather
// than defining a pointer return contract. New C++ callers use SetConfig.
__attribute__((naked)) void* NFS_THISCALL ActionQueue_SetConfig(
    [[maybe_unused]] void* self, [[maybe_unused]] void* config,
    [[maybe_unused]] void* label) {
    __asm__ volatile(
        "movl 8(%%esp), %%eax\n"
        "movl 4(%%esp), %%edx\n"
        "movl %%eax, 0x278(%%ecx)\n"
        "movl 0x268(%%ecx), %%eax\n"
        "movl %%edx, 8(%%esp)\n"
        "movl %%eax, 4(%%esp)\n"
        "jmp %c0\n"
        : : "i"(&Init_648040) : "eax", "edx", "memory");
}
}  // namespace nfs::message

namespace nfs::frontend {
void NFS_THISCALL Reset_642d70(void* self) {
    static_cast<message::ActionQueue*>(self)->Reset();
}
void NFS_THISCALL ApplyToggle_644060(void* self, unsigned char wanted) {
    static_cast<message::ActionQueue*>(self)->SetEnabled(wanted);
}
}
namespace nfs::init {
unsigned NFS_THISCALL PushSample(void* self, const void* sample) {
    return static_cast<message::ActionQueue*>(self)->PushSample({sample});
}

void NFS_THISCALL SetPort_648140(void* self, int port) {
    static_cast<message::ActionQueue*>(self)->SetPort(port);
}
}
namespace nfs::leaf18 {
void NFS_THISCALL SettleFlag_633d10(void* self) {
    static_cast<message::ActionQueue*>(self)->RefreshState();
}
}

NFS_BIND_CODE(0x00628f10, nfs::init::PushSample);
NFS_DIAGNOSTIC_CODE(0x00628f10, nfs::init::PushSample);
NFS_BIND_CODE(0x00633d90, nfs::message::Advance_633d90);
NFS_DIAGNOSTIC_CODE(0x00633d90, nfs::message::Advance_633d90);
NFS_BIND_CODE(0x00633dc0, nfs::message::Current_633dc0);
NFS_DIAGNOSTIC_CODE(0x00633dc0, nfs::message::Current_633dc0);

NFS_BIND_CODE(0x00644060, nfs::frontend::ApplyToggle_644060);
NFS_DIAGNOSTIC_CODE(0x00644060, nfs::frontend::ApplyToggle_644060);
NFS_BIND_CODE(0x00648140, nfs::init::SetPort_648140);
NFS_DIAGNOSTIC_CODE(0x00648140, nfs::init::SetPort_648140);
NFS_BIND_CODE(0x00643fc0, nfs::message::ActionQueue_ActionQueue);
NFS_DIAGNOSTIC_CODE(0x00643fc0, nfs::message::ActionQueue_ActionQueue);
NFS_BIND_CODE(0x00648160, nfs::message::ActionQueue_SetConfig);
NFS_DIAGNOSTIC_CODE(0x00648160, nfs::message::ActionQueue_SetConfig);
NFS_BIND_CODE(0x00648040, nfs::message::Init_648040);
NFS_DIAGNOSTIC_CODE(0x00648040, nfs::message::Init_648040);
NFS_BIND_CODE(0x00633d10, nfs::leaf18::SettleFlag_633d10);
NFS_DIAGNOSTIC_CODE(0x00633d10, nfs::leaf18::SettleFlag_633d10);
NFS_BIND_CODE(0x00642d70, nfs::frontend::Reset_642d70);
NFS_DIAGNOSTIC_CODE(0x00642d70, nfs::frontend::Reset_642d70);
NFS_BIND_CODE(0x006440b0, nfs::message::Accept_6440b0);
NFS_DIAGNOSTIC_CODE(0x006440b0, nfs::message::Accept_6440b0);
NFS_BIND_CODE(0x00644180, nfs::message::Replay_644180);
NFS_DIAGNOSTIC_CODE(0x00644180, nfs::message::Replay_644180);
NFS_BIND_CODE(0x006466b0, nfs::message::Destroy_6466b0);
NFS_DIAGNOSTIC_CODE(0x006466b0, nfs::message::Destroy_6466b0);
NFS_BIND_CODE(0x00648db0, nfs::message::Construct_648db0);
NFS_DIAGNOSTIC_CODE(0x00648db0, nfs::message::Construct_648db0);

namespace nfs::message {
unsigned char NFS_THISCALL Flag280_626d70(const void* self) {
    return static_cast<const ActionQueue*>(self)->ActiveDevice();
}
unsigned NFS_THISCALL HasWork_626dd0(const void* self) {
    return static_cast<const ActionQueue*>(self)->IsEnabled() ? 1u : 0u;
}
}
NFS_BIND_CODE(0x00626d70, nfs::message::Flag280_626d70);
NFS_DIAGNOSTIC_CODE(0x00626d70, nfs::message::Flag280_626d70);
NFS_BIND_CODE(0x00626dd0, nfs::message::HasWork_626dd0);
NFS_DIAGNOSTIC_CODE(0x00626dd0, nfs::message::HasWork_626dd0);

namespace nfs::init {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}

// 644850 forwards the full acceptance reply from 6440b0.
unsigned NFS_THISCALL Report_644850(void* self, unsigned char flag) {
    const unsigned value = At<unsigned>(self, 0x268);
    if (static_cast<int>(value) < 0 || At<unsigned char>(self, 0x280) == flag) {
        return value;
    }
    unsigned message[3];
    message[0] = flag != 0u ? 0x87u : 0x88u;
    message[1] = value;
    message[2] = 0u;
    return static_cast<::nfs::message::ActionQueue*>(self)->Accept({message});
}
}

NFS_BIND_CODE(0x00644850, nfs::init::Report_644850);
NFS_DIAGNOSTIC_CODE(0x00644850, nfs::init::Report_644850);

namespace nfs::message {

void NFS_THISCALL FlushInputPlayerQueue(void* player) {
    reinterpret_cast<ActionQueue*>(static_cast<char*>(player) + 0x10)->Reset();
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0068cfd0, nfs::message::FlushInputPlayerQueue);
NFS_DIAGNOSTIC_CODE(0x0068cfd0, nfs::message::FlushInputPlayerQueue);
