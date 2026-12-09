#if defined(__i386__)
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#endif
#include "game/audio/mixing/voice_mix_ring.h"
#include "core/fill.h"
#include <bit>
#include <cstdint>

namespace nfs::audio {
namespace {
#if defined(__x86_64__)
VoiceMixRingServices services{};
void* Allocate(unsigned bytes) { return services.allocate(services.context, bytes); }
void Free(void* block) { services.release(services.context, block); }
#else
void* Allocate(unsigned bytes) { return ::nfs::memory::AllocateNetworkBlock(bytes); }
void Free(void* block) { ::nfs::memory::HeapFree(block); }
#endif
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short HalfWord __attribute__((may_alias));
int* Half(VoiceMixRingState* ring, unsigned index) {
    auto* const cell = reinterpret_cast<int* volatile*>(reinterpret_cast<std::uintptr_t>(ring)
        + offsetof(VoiceMixRingState, halves) + index * sizeof(int*));
    return *cell;
}
volatile Word& Ready(VoiceMixRingState* ring, unsigned index) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<std::uintptr_t>(ring)
        + offsetof(VoiceMixRingState, ready) + index * 4u);
}
volatile Word& TailWord(VoiceMixRingState* ring, unsigned index) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<std::uintptr_t>(ring)
        + offsetof(VoiceMixRingState, unk_18) + index * 4u);
}
unsigned MaximumMagnitude(VoiceMixRingState* ring, const int* samples) {
    unsigned largest = 0;
    unsigned index = 0;
    do {
        const int value = reinterpret_cast<const volatile int*>(samples)[index];
        const unsigned bits = std::bit_cast<unsigned>(value);
        const unsigned magnitude = value < 0 ? 0u - bits : bits;
        if (largest < magnitude) largest = magnitude;
        const int freshCount = ring->sampleCount;
        ++index;
        if (std::bit_cast<int>(index) >= freshCount) break;
    } while (true);
    return largest;
}
void CopyLowWords(void* output, const int* samples, int count) {
    const std::uintptr_t out = reinterpret_cast<std::uintptr_t>(output);
    const std::uintptr_t in = reinterpret_cast<std::uintptr_t>(samples);
    for (unsigned index = 0; index < static_cast<unsigned>(count); ++index) {
        const unsigned short sample = *reinterpret_cast<const volatile HalfWord*>(in + index * 4u);
        *reinterpret_cast<volatile HalfWord*>(out + index * 2u) = sample;
    }
}
// 0x00866E20: sign-extend the wrapped doubled sample and scale, then
// keep bits 32..47 of their product. Read/write each sample in order.
void CompressHighWords(void* output, const int* samples, unsigned largest, int count) {
    const int scale = std::bit_cast<int>((0x7fffffffu / largest) * 0x7fffu);
    auto* const out = static_cast<volatile HalfWord*>(output);
    const auto* const in = static_cast<const volatile Word*>(static_cast<const void*>(samples));
    for (int index = 0; index < count; ++index) {
        const int doubled = std::bit_cast<int>(in[index] << 1u);
        const unsigned long long product = static_cast<unsigned long long>(doubled) *
                                           static_cast<unsigned long long>(scale);
        out[index] = static_cast<HalfWord>(product >> 32u);
    }
}
}

VoiceMixRingState* VoiceMixRing::CreateIncoming(const volatile ArgumentWord* input) {
    auto* const ring = static_cast<VoiceMixRingState*>(Allocate(sizeof(VoiceMixRingState)));
    if (!ring) return nullptr;
    ring->cursor = 0;
    ring->sampleCount = 0;
    ring->halves[0] = nullptr;
    ring->halves[1] = nullptr;
    ring->ready[0] = 0;
    const unsigned count = input[0];
    ring->ready[1] = 0;
    ring->unk_18[0] = 0;
    ring->unk_18[1] = 0;
    const unsigned bytes = count * 8u;
    ring->sampleCount = std::bit_cast<int>(count);
    auto* const block = static_cast<int*>(Allocate(bytes));
    ring->halves[0] = block;
    if (!block) {
        Free(ring);
        return nullptr;
    }
    FillBlock(block, 0, bytes);
    int* const freshFirst = ring->halves[0];
    ring->halves[1] = reinterpret_cast<int*>(reinterpret_cast<std::uintptr_t>(freshFirst) + count * 4u);
    return ring;
}

void VoiceMixRing::Release(VoiceMixRingState* ring) {
    int* const block = ring->halves[0];
    Free(block);
    Free(ring);
}

#if defined(__i386__)
int VoiceMixRing::DrainIncoming(const volatile ArgumentWord* input) {
    auto* const ring = reinterpret_cast<VoiceMixRingState*>(input[0]);
    const unsigned initialCursor = std::bit_cast<unsigned>(ring->cursor);
    if (Ready(ring, initialCursor) == 0) return 0;
    int* const samples = Half(ring, initialCursor);
    const int count = ring->sampleCount;
    if (count > 0) {
        const unsigned largest = MaximumMagnitude(ring, samples);
        void* const output = reinterpret_cast<void*>(input[1]);
        if (largest >= 0x7fff) CompressHighWords(output, samples, largest, count);
        else CopyLowWords(output, samples, count);
    }
    const unsigned bytes = std::bit_cast<unsigned>(ring->sampleCount) * 4u;
    FillBlock(samples, 0, bytes);
    const unsigned readyIndex = std::bit_cast<unsigned>(ring->cursor);
    Ready(ring, readyIndex) = 0;
    const unsigned tailIndex = std::bit_cast<unsigned>(ring->cursor);
    TailWord(ring, tailIndex) = 0;
    const int cursor = ring->cursor;
    const unsigned replyCount = std::bit_cast<unsigned>(ring->sampleCount);
    const int result = std::bit_cast<int>(replyCount * 2u);
    ring->cursor = cursor == 0 ? 1 : 0;
    return result;
}
#else
void SetVoiceMixRingServices(const VoiceMixRingServices& value) { services = value; }
int VoiceMixRing::DrainNative(VoiceMixRingState* ring, void* output) {
    const unsigned initialCursor = std::bit_cast<unsigned>(ring->cursor);
    if (Ready(ring, initialCursor) == 0) return 0;
    int* const samples = Half(ring, initialCursor);
    const int count = ring->sampleCount;
    if (count > 0) {
        const unsigned largest = MaximumMagnitude(ring, samples);
        if (largest >= 0x7fff) CompressHighWords(output, samples, largest, count);
        else CopyLowWords(output, samples, count);
    }
    const unsigned bytes = std::bit_cast<unsigned>(ring->sampleCount) * 4u;
    FillBlock(samples, 0, bytes);
    const unsigned readyIndex = std::bit_cast<unsigned>(ring->cursor);
    Ready(ring, readyIndex) = 0;
    const unsigned tailIndex = std::bit_cast<unsigned>(ring->cursor);
    TailWord(ring, tailIndex) = 0;
    const int cursor = ring->cursor;
    const unsigned replyCount = std::bit_cast<unsigned>(ring->sampleCount);
    const int result = std::bit_cast<int>(replyCount * 2u);
    ring->cursor = cursor == 0 ? 1 : 0;
    return result;
}
#endif
} // namespace nfs::audio
