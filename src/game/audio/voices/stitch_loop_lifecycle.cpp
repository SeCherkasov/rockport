#include "game/memory/runtime_memory.h"
#include "game/audio/voices/stitch_loop_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
using namespace loopdetail;
namespace {
struct Construction {
    StitchLoop* self;
    unsigned key;
    attrib::CollectionHandle instance;
    volatile int credit;
};
void ReleaseAttributes(void* payload) {
    auto& frame = *static_cast<Construction*>(payload);
    if (frame.credit == 0) attrib::HandleRelease(&frame.instance);
}
// The two zero words for HandleInit are already pending during FindCollection.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void BindAttributes(Construction* frame) {
    StitchLoop* const self = frame->self;
    const unsigned key = frame->key;
    auto* instance = &frame->instance;
    asm volatile("mov %[key],%%eax\n\tpush $0\n\tpush $0\n\tpush %%eax\n\tpush $0x3473edcd\n\t"
        "mov %[self],%%ecx\n\tmovl $0,8(%%ecx)\n\tmovl $0,12(%%ecx)\n\t"
        "mov %%eax,(%%ecx)\n\t"
        "call %P[find]\n\tadd $8,%%esp\n\tpush %%eax\n\t"
        "mov %[instance],%%ecx\n\tcall %P[bind]"
        : : [key] "m"(key), [self] "m"(self), [instance] "m"(instance),
            [find] "i"(&attrib::FindCollection), [bind] "i"(&attrib::HandleInit)
        : "eax", "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* BankAttribute(Construction* frame) {
    auto* instance = &frame->instance;
    auto* credit = &frame->credit;
    void* value;
    asm volatile("push $0\n\tpush $0x1553cd23\n\tmov %[credit],%%eax\n\t"
        "movl $0,(%%eax)\n\tmov %[instance],%%ecx\n\tcall %P[get]"
        : "=a"(value) : [instance] "m"(instance), [credit] "m"(credit),
          [get] "i"(&attrib::GetValuePtr)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return value;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* CountAttribute(Construction* frame, StitchLoop* self, unsigned descriptor) {
    auto* instance = &frame->instance;
    void* value;
    asm volatile("push $0\n\tpush $0xad8c27f5\n\tmov %[self],%%eax\n\t"
        "mov %[descriptor],%%edx\n\tmov %%edx,4(%%eax)\n\t"
        "mov %[instance],%%ecx\n\tcall %P[get]"
        : "=a"(value) : [instance] "m"(instance), [self] "m"(self),
          [descriptor] "m"(descriptor), [get] "i"(&attrib::GetValuePtr)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return value;
}
}
namespace {
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* TakeInitialVoice(StitchLoop* self, unsigned count) {
    void* poolCell = reinterpret_cast<void*>(NFS_AT(bss_009120C8));
    void* result;
    namespace memory = ::nfs::memory;
    asm volatile("push $0\n\tmov %[self],%%eax\n\tmov %[count],%%edx\n\t"
        "mov %%dx,16(%%eax)\n\tmov %%dx,18(%%eax)\n\t"
        "mov %[pool],%%ecx\n\tmov (%%ecx),%%ecx\n\tpush $1\n\tcall %P[take]"
        : "=a"(result) : [self] "m"(self), [count] "m"(count), [pool] "m"(poolCell),
          [take] "i"(&memory::TakeChunks_465fd0)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}
StitchLoop* StitchLoop::Construct(const volatile unsigned& keyWord) {
    // Native EAX captures the key before any object publication or callback.
    const unsigned key = keyWord;
    Construction frame;
    frame.self = this;
    frame.key = key;
    frame.credit = -1;
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& frame = *static_cast<Construction*>(payload);
        StitchLoop* const self = frame.self;
        BindAttributes(&frame);
        void* bank = BankAttribute(&frame);
        if (bank == nullptr) bank = attrib::DefaultValuePtr(4);
        // Native holds the playback ring before reading the bank value.
        void* playback = reinterpret_cast<void*>(Word(NFS_OBJ(bss_00911FA8, .field_00), 0x88));
        unsigned position = Word(bank);
        asm volatile("" : "+r"(playback), "+r"(position) : : "memory");
        void* node = stl::RingNodeAt_45d380(static_cast<unsigned char*>(playback) + 4, position);
        const unsigned descriptor = Word(node, 8);
        void* count = CountAttribute(&frame, self, descriptor);
        if (count == nullptr) count = attrib::DefaultValuePtr(4);
        const unsigned loops = At<unsigned short>(count, 0);
        void* block = TakeInitialVoice(self, loops);
        StitchWrapper* voice = nullptr;
        if (block != nullptr)
            voice = static_cast<StitchWrapper*>(cStichWrapper_cStichWrapper(
                block, self->descriptor));
        self->StartVoice(0, static_cast<StitchWrapper*>(Opaque(static_cast<void*>(voice))));
        frame.credit = -1;
        attrib::HandleRelease(&frame.instance);
    }, ReleaseAttributes, &frame);
    return this;
}
void StitchLoop::Destroy() {
    void* first = voices[0];
    if (first != nullptr) DeleteVoice(first);
    void* second = voices[1];
    if (second != nullptr) DeleteVoice(second);
}
StitchLoop* StitchLoop::Delete(const volatile unsigned& flagsWord) {
    Destroy();
    const auto& flags = reinterpret_cast<const volatile unsigned char&>(flagsWord);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(this);
    return this;
}
}
