#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/stream_bank_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
void NFS_THISCALL StartupGinsu(void*);
int RegisterUnderMutex(void*);
int Csis_Class_CreateInstance(unsigned, unsigned, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
using namespace streamdetail;
namespace {
struct Acquisition {
    StreamBank* self;
    // Native +10 is first the wanted mode, then the first node's readback.
    union { int wanted; void* reading; } scratch;
    // Native +14 holds each allocation, then the discarded second readback.
    void* allocationOrReading;
    volatile int credit;
    void* sourceAfterReading;
};

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateReverb(int wanted, void* scratch) {
    void* result;
    asm volatile(
        "mov %[wanted],%%eax\n\t"
        "mov %[scratch],%%edx\n\t"
        "push $0x6c\n\t"
        "mov %%eax,(%%edx)\n\t"
        "call %P[allocate]\n\t"
        "add $4,%%esp"
        : "=a"(result)
        : [wanted] "m"(wanted), [scratch] "m"(scratch),
          [allocate] "i"(&::nfs::audio::MessageBankRuntime::AllocateNodeLocked)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Both builders publish their parameter suffix with the exact three native
// argument words already on the stack. EBP-backed operands survive PUSH/CALL.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int BuildReverb(void* node, int mode) {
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

__attribute__((noipa, optimize("no-omit-frame-pointer")))
int BuildSource(void* node, int volume) {
    int result;
    asm volatile(
        "mov %[node],%%esi\n\tlea 4(%%esi),%%edi\n\t"
        "mov %[volume],%%eax\n\txor %%edx,%%edx\n\t"
        "push %%esi\n\tpush %%edi\n\tpush %[list]\n\t"
        "mov %%eax,(%%edi)\n\t"
        "mov %%edx,0x08(%%esi)\n\tmov %%edx,0x0c(%%esi)\n\t"
        "mov %%edx,0x10(%%esi)\n\tmov %%edx,0x14(%%esi)\n\t"
        "movl $0x61a8,0x18(%%esi)\n\tmov %%edx,0x1c(%%esi)\n\t"
        "movl $0x7fff,0x20(%%esi)\n\tmov %%edx,0x24(%%esi)\n\t"
        "call %P[build]\n\tadd $12,%%esp"
        : "=a"(result)
        : [node] "m"(node), [volume] "m"(volume),
          [list] "i"(NFS_AT_INT(bss_00914814)),
          [build] "i"(&Csis_Class_CreateInstance)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

int Volume(StreamBank* self, int ceiling) {
    void* const settings = At<void*>(At<void*>(self, 0x18), 0xd8);
    return Clamp(At<int>(settings, 0x94), 0, ceiling);
}
void Retry(void* node, unsigned list, unsigned request) {
    Guarded_83198b(reinterpret_cast<void*>(list), reinterpret_cast<void*>(request));
    Csis_Class_CreateInstance(list, reinterpret_cast<unsigned>(Field(node, 4)), node);
}
void Rollback(void* payload) {
    auto& f = *static_cast<Acquisition*>(payload);
    // Native independent credits0/1 use funclets86D280/86D28B, both aliases
    // of the accepted registry-free provider; even a null allocation is sent.
    if (f.credit >= 0) RegisterUnderMutex(f.allocationOrReading);
}
void InitializeReverb(void* payload) {
    auto& f = *static_cast<Acquisition*>(payload);
    void* const node = f.allocationOrReading;
    if (node != nullptr) {
        At<int>(node, 4) = Volume(f.self, 0x63);
        const int wanted = At<int>(&f.scratch);
        for (unsigned offset = 8; offset <= 0x30; offset += 4)
            At<unsigned>(node, offset) = 0;
        if (BuildReverb(node, Clamp(wanted, 0, 2)) < 0)
            Retry(node, NFS_AT_INT(bss_00914824), NFS_AT_INT(data_008F0248));
    }
    At<void*>(f.self, 0x28) = node;
    void* const handle = At<void*>(node);
    f.credit = -1;
    At<void*>(&f.scratch) = nullptr;
    if (handle != nullptr) MessageBankNodeLists::ReadReferenceCount(handle, &f.scratch.reading);
    const unsigned short reading = At<unsigned short>(&f.scratch);
    f.sourceAfterReading = At<void*>(f.self, 0x14);
    At<unsigned short>(f.self, 0x1c) = reading;
}
void InitializeSource(void* payload) {
    auto& f = *static_cast<Acquisition*>(payload);
    void* const node = f.allocationOrReading;
    if (node != nullptr && BuildSource(node, Volume(f.self, 0x3c)) < 0)
        Retry(node, NFS_AT_INT(bss_00914814), NFS_AT_INT(data_008F0260));
    At<void*>(f.self, 0x30) = node;
    void* const handle = At<void*>(node);
    f.credit = -1;
    f.allocationOrReading = nullptr;
    if (handle != nullptr) MessageBankNodeLists::ReadReferenceCount(handle, &f.allocationOrReading);
}
}

void StreamBank::AcquireNodes() {
    StartupGinsu(this);
    Acquisition frame;
    frame.self = this;
    frame.allocationOrReading = AllocateReverb(At<int>(this, 0x2c), &frame.scratch);
    frame.credit = 0;
    platform::RunWithRuntimeCleanup(InitializeReverb, Rollback, &frame);
    void* const body = At<void*>(frame.sourceAfterReading, 0x34);
    if (At<unsigned>(body, 0x228) != 0) return;
    void* const settings = At<void*>(At<void*>(this, 0x18), 0xd8);
    if (At<unsigned char>(settings, 0xa3) == 0) return;
    frame.allocationOrReading = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28);
    frame.credit = 1;
    platform::RunWithRuntimeCleanup(InitializeSource, Rollback, &frame);
}
}
