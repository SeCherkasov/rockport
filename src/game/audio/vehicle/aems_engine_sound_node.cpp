#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/aems_engine_sound_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
void NFS_THISCALL SetCsisName_4b8db0(void*, void*);
int RegisterUnderMutex(void*);
int Csis_Class_CreateInstance(unsigned, unsigned, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
using namespace aemsenginedetail;
namespace {
struct Acquisition {
    AemsEngineSound* self;
    // Native +0C: saved allocation until credit release, then full readback.
    void* allocationOrReading;
    volatile int credit;
};
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int BuildNode(void* node, int mode) {
    int result;
    asm volatile(
        "mov %[node],%%esi\n\tlea 4(%%esi),%%edi\n\t"
        "mov %[mode],%%eax\n\txor %%edx,%%edx\n\t"
        "push %%esi\n\tpush %%edi\n\tpush %[list]\n\t"
        "mov %%eax,0x34(%%esi)\n\t"
        "mov %%edx,0x38(%%esi)\n\tmov %%edx,0x3c(%%esi)\n\t"
        "mov %%edx,0x40(%%esi)\n\tmov %%edx,0x44(%%esi)\n\t"
        "mov %%edx,0x48(%%esi)\n\tmov %%edx,0x4c(%%esi)\n\t"
        "mov %%edx,0x50(%%esi)\n\tmov %%edx,0x54(%%esi)\n\t"
        "mov %%edx,0x58(%%esi)\n\tmov %%edx,0x5c(%%esi)\n\t"
        "mov %%edx,0x60(%%esi)\n\tmov %%edx,0x64(%%esi)\n\t"
        "mov %%edx,0x68(%%esi)\n\t"
        "call %P[build]\n\tadd $12,%%esp"
        : "=a"(result)
        : [node] "m"(node), [mode] "m"(mode),
          [list] "i"(NFS_AT_INT(bss_00914824)),
          [build] "i"(&Csis_Class_CreateInstance)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}


void Rollback(void* payload) {
    auto& frame = *static_cast<Acquisition*>(payload);
    if (frame.credit >= 0) RegisterUnderMutex(frame.allocationOrReading);
}
void Initialize(void* payload) {
    auto& frame = *static_cast<Acquisition*>(payload);
    void* const node = frame.allocationOrReading;
    if (node != nullptr) {
        void* const settings = At<void*>(At<void*>(frame.self, 0x18), 0xd8);
        const int volume = At<int>(settings, 0x94);
        const int wanted = At<int>(frame.self, 0x2c);
        At<int>(node, 4) = Clamp(volume, 0, 0x63);
        for (unsigned offset = 8; offset <= 0x30; offset += 4)
            At<unsigned>(node, offset) = 0;
        if (BuildNode(node, Clamp(wanted, 0, 2)) < 0) {
            Guarded_83198b(reinterpret_cast<void*>(NFS_AT_INT(bss_00914824)),
                          reinterpret_cast<void*>(NFS_AT_INT(data_008F0248)));
            Csis_Class_CreateInstance(NFS_AT_INT(bss_00914824),
                reinterpret_cast<unsigned>(Field(node, 4)), node);
        }
    }
    frame.credit = -1;
    At<void*>(frame.self, 0x28) = node;
    if (node == nullptr) {
        Global<volatile unsigned>(NFS_AT(bss_00914318)) = 0;
        return;
    }
    void* const handle = At<void*>(node);
    At<void*>(&frame.allocationOrReading) = nullptr;
    if (handle != nullptr) MessageBankNodeLists::ReadReferenceCount(handle, &frame.allocationOrReading);
    Global<volatile unsigned>(NFS_AT(bss_00914318)) =
        At<unsigned>(&frame.allocationOrReading);
}
}
unsigned AemsEngineSound::AcquireNode() {
    void* const heldReadings = At<void*>(this, 0x10);
    if (heldReadings != nullptr) At<unsigned>(heldReadings, 0x3c) = 1;
    void* const world = Global<void* volatile>(NFS_AT(bss_00911FA8));
    SetCsisName_4b8db0(world, this);
    void* const allocation = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x6c);
    Acquisition frame{this, allocation, 0};
    platform::RunWithRuntimeCleanup(&Initialize, &Rollback, &frame);
    return At<unsigned>(&frame.allocationOrReading);
}
}
