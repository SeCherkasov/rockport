#if defined(__i386__)
#include "game/audio/controllers/master_volume_sound_detail.h"
#include "game/audio/effects/sound_channel_limit_storage.h"
#include "game/memory/allocation/heap.h"
#include "platform/runtime_cleanup.h"
namespace nfs::audio {
namespace {
using namespace mastervolumedetail;
// Physical incoming placed is replaced by the class word while the pool
// argument is already pending. The original placed value selects the tag.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PublishNameAndLargest(volatile unsigned* placed, unsigned pool) {
    unsigned result;
    asm volatile(
        "movl %[name],%%eax\n\tpushl %%esi\n\tmovl %%eax,(%%edi)\n\t"
        "call %P[largest]\n\taddl $4,%%esp"
        : "=a"(result), "+D"(placed), "+S"(pool)
        : [name] "m"(*reinterpret_cast<unsigned*>(NFS_AT_INT(data_008EE770))),
          [largest] "i"(&memory::HeapLargestFreeBlock)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
// 4BEFF9..4BF017 and 4BF04D..4BF06B: three DumpPool words survive
// across the following two Allocate words, retired by one ADD20.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* DumpAndAllocate(unsigned pool, unsigned flags) {
    void* result;
    asm volatile(
        "pushl $0x7fffffff\n\tpushl $0\n\tpushl %%esi\n\tcall %P[dump]\n\t"
        "pushl %%edi\n\tpushl $0x28\n\tcall %P[allocate]\n\taddl $20,%%esp"
        : "=a"(result), "+S"(pool), "+D"(flags)
        : [dump] "i"(&memory::HeapDumpPool), [allocate] "i"(&memory::HeapAlloc)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
struct Allocation {
    MasterVolumeSoundController* block;
    volatile int credit;
};
void ConstructAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    if (allocation.block != nullptr) allocation.block->Construct();
    allocation.credit = -1;
}
void ReleaseAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    const int credit = allocation.credit;
    allocation.credit = -1;
    // Map8CD9B4 has independent states 0/1; both native actions86BA90/
    // 86BAA3 call accepted Free4B8770, which reads only the original block.
    if (credit >= 0 && allocation.block != nullptr) memory::HeapFree(allocation.block);
}
}
MasterVolumeSoundController* MasterVolumeSoundController::Construct() {
    base.Initialize();
    auto* fields = static_cast<volatile MasterVolumeSoundController*>(this);
    fields->unk_24 = 0;
    fields->base.vtable = NFS_AT_INT(rdata_00896DB8);
    volatile unsigned* values = SoundChannelLimitWords();
    asm volatile("" : "+r"(values) : : "memory");
    for (unsigned i = 0; i != kSoundChannelLimitCount; ++i) values[i] = 0;
    return this;
}
void MasterVolumeSoundController::Destroy() {
    static_cast<volatile MasterVolumeSoundController*>(this)->base.vtable = NFS_AT_INT(rdata_00896AF0);
    base.Destroy();
}
MasterVolumeSoundController* MasterVolumeSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0 && this != nullptr)
        memory::HeapFree(this);
    return this;
}
MasterVolumeSoundController* MasterVolumeSoundController::Create(volatile unsigned& placed) {
    unsigned flags = placed == 0 ? 0x1000u : 0x1040u;
    asm volatile("" : "+r"(flags) : : "memory");
    const unsigned pool = PoolFlags();
    const int largest = std::bit_cast<int>(PublishNameAndLargest(&placed, pool));
    void* block;
    if (largest >= 0x28)
        block = memory::HeapAlloc(0x28, (PoolFlags() & 0xfu) + flags);
    else
        block = DumpAndAllocate(PoolFlags(), flags);
    Allocation allocation{static_cast<MasterVolumeSoundController*>(block), flags == 0x1000u ? 0 : 1};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &allocation);
    return allocation.block;
}
}  // namespace nfs::audio

#endif
