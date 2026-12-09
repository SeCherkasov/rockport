#include "game/audio/voices/sample_wrapper.h"
#include "game/audio/voices/sample_registry.h"
#include "game/audio/voices/stitch_playback.h"
#include "game/audio/voices/stitch_playback_banks.h"
#include "game/audio/voices/stitch_wrapper_detail.h"
#include "game/containers/pair_array.h"
#include "game/memory/pools/slotpool.h"

namespace nfs::audio {
int PruneSamples_4cece0(int, int, int);
}

namespace nfs::audio {
using namespace stitchdetail;
namespace {
using PairVector = array::pairs::PairVec;

PairVector* CategoryPairs(int category) {
    return reinterpret_cast<PairVector*>(playbackdetail::Bank(static_cast<unsigned>(category)));
}

// Native captures the vptr, publishes wanted, then reads slot+C while pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void GrowAndReserve(PairVector* pairs, unsigned wanted) {
    asm volatile(
        "mov %[pairs],%%esi\n\t"
        "mov (%%esi),%%edx\n\t"
        "push %[wanted]\n\tmov %%esi,%%ecx\n\t"
        "call *12(%%edx)\n\t"
        "push %%eax\n\tmov %%esi,%%ecx\n\tcall %P[reserve]\n\t"
        : : [pairs] "m"(pairs), [wanted] "m"(wanted),
            [reserve] "i"(&array::pairs::PairReserve)
        : "eax", "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Both cdecl packets stay on the stack until the second sweep returns.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PruneRound(const volatile int& category, int round, unsigned excess) {
    asm volatile(
        "push %%esi\n\tpush %%edi\n\tpush (%%ebx)\n\t"
        "call %P[pairs]\n\tsub %%eax,%%esi\n\t"
        "mov (%%ebx),%%ecx\n\t"
        "push %%esi\n\tpush %%edi\n\tpush %%ecx\n\t"
        "call %P[samples]\n\tadd $24,%%esp\n\tsub %%eax,%%esi\n\t"
        : "+S"(excess), "+D"(round)
        : "b"(&category),
          [pairs] "i"(&PrunePlayBack_4ceb80), [samples] "i"(&PruneSamples_4cece0)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return excess;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishSettingsAndPlay(StitchWrapper* self, unsigned second) {
    asm volatile(
        "mov %[self],%%esi\n\tmov %[second],%%eax\n\t"
        "lea 4(%%esi),%%edx\n\tpush %%edx\n\tmov %%eax,12(%%esi)\n\t"
        "mov %%esi,%%ecx\n\tcall %P[play]\n\t"
        : : [self] "m"(self), [second] "m"(second), [play] "i"(&cStichWrapper_Play)
        : "eax", "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void StitchWrapper::Play(const volatile unsigned& settingsWord) {
    const void* block = reinterpret_cast<const void*>(settingsWord);
    asm volatile("" : "+r"(block) : : "memory");
    StitchDescriptor* const initialDescriptor = descriptor;
    const volatile int category = initialDescriptor->category;
    if (!IsSampleCategory(category)) return;
    if (block != nullptr) {
        CopySettings(settings, block);
        const unsigned product = settings.level * 0x7fffu;
        const int signedProduct = __builtin_bit_cast(int, product);
        settings.level = static_cast<unsigned>(signedProduct >> 15);
    }
    TakeSamples(initialDescriptor);
    TrimCategory(category);
}

void StitchWrapper::TakeSamples(StitchDescriptor* initialDescriptor) {
    if (initialDescriptor->sampleCount == 0) return;
    unsigned index = 0;
    unsigned offset = 0;
    do {
        void* chunk = nullptr;
        void* const pool = NFS_OBJ(bss_009120C4);
        bool available = false;
        if (pool != nullptr) {
            const unsigned cursor = Word(pool, 0x18);
            const unsigned end = Word(pool, 0x2c);
            available = cursor != end;
        }
        if (available) {
            chunk = static_cast<memory::SlotPool*>(pool)->AllocateChain(1, nullptr);
            if (chunk != nullptr) {
                const unsigned payload = reinterpret_cast<unsigned>(descriptor->samples);
                static_cast<SampleWrapper*>(chunk)->Initialize(
                    reinterpret_cast<SampleDescriptor*>(payload + offset));
            }
        }
        samples[index] = chunk;
        if (chunk != nullptr) {
            At<unsigned>(chunk, 0) = 1;
            const int category = descriptor->category;
            void* const current = samples[index];
            PairVector* const pairs = CategoryPairs(category);
            const unsigned count = Word(pairs, 0xc);
            if (count >= Word(pairs, 8)) GrowAndReserve(pairs, count + 1u);
            // Count precedes data in the native post-reserve reloads.
            const unsigned freshCount = Word(pairs, 0xc);
            const unsigned data = Word(pairs, 4);
            const unsigned place = data + freshCount * 8u;
            if (place != 0) {
                At<void*>(reinterpret_cast<void*>(place), 0) = current;
                At<void*>(reinterpret_cast<void*>(place), 4) = this;
            }
            At<unsigned>(pairs, 0xc) = Word(pairs, 0xc) + 1u;
        }
        StitchDescriptor* const fresh = descriptor;
        const unsigned count = fresh->sampleCount;
        ++index;
        offset += 0x10;
        if (index >= count) break;
    } while (true);
}

void StitchWrapper::TrimCategory(const volatile int& category) {
    const int heldCategory = category;
    SampleRegistry* const registry = FindSampleRegistry(heldCategory);
    if (registry == nullptr) return;
    const unsigned pairCountAddress = NFS_AT(bss_009123EC) +
        static_cast<unsigned>(heldCategory) * 0x168u;
    pending = 1;
    const unsigned pairCount = Word(reinterpret_cast<void*>(pairCountAddress));
    const unsigned sampleCount = Word(registry, offsetof(SampleRegistry, count));
    unsigned excess = pairCount + sampleCount - 0x19u;
    if (__builtin_bit_cast(int, excess) <= 0) return;
    int round = 0;
    for (;;) {
        excess = PruneRound(category, round, excess);
        if (excess == 0 || round == 10) return;
        ++round;
    }
}

void StitchWrapper::PlaySettings(const volatile unsigned* arguments) {
    unsigned first = arguments[0];
    unsigned third = arguments[2];
    asm volatile("" : "+r"(first), "+r"(third) : : "memory");
    settings.level = first;
    settings.unk_0c = third;
    const unsigned second = arguments[1];
    PublishSettingsAndPlay(this, second);
}

}  // namespace nfs::audio
