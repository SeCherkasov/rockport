#include "game/audio/codecs/big_endian_pcm_codec.h"
#include "game/memory/allocation/network_heap.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include <bit>


namespace nfs::audio {
namespace {
using SampleByte = unsigned char;
using SampleSum = unsigned __attribute__((may_alias));
volatile SampleByte& Byte(unsigned address) {
    return *reinterpret_cast<volatile SampleByte*>(address);
}
volatile SampleSum& Sum(unsigned address) {
    return *reinterpret_cast<volatile SampleSum*>(address);
}
} // namespace

void* BigEndianPcmCodec::CreateIncoming(const volatile int* parameter) {
    void* const block = ::nfs::memory::AllocateNetworkBlock(sizeof(BigEndianPcmInstance));
    // The allocator may update the caller's original parameter cell.
    const int held_parameter = *parameter;
    auto& instance = *static_cast<volatile BigEndianPcmInstance*>(block);
    instance.functions = NFS_AT(rdata_008C8458);
    instance.parameter = held_parameter;
    return block; // Allocation failure is unchecked in the native factory.
}

__attribute__((naked, noipa)) void* BigEndianPcmCodec::Create(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}

int BigEndianPcmCodec::WriteSamples(void*, unsigned char* output,
                                   const unsigned char* input, int samples) {
    const unsigned start = reinterpret_cast<unsigned>(output);
    unsigned cursor = start;
    if (samples > 0) {
        const unsigned source = reinterpret_cast<unsigned>(input);
        for (unsigned index = 0; index < static_cast<unsigned>(samples); ++index) {
            const SampleByte high = Byte(source + index * 2u + 1u);
            Byte(cursor) = high;
            // Output can alias this sample: read its low byte after the first store.
            const SampleByte low = Byte(source + index * 2u);
            ++cursor;
            Byte(cursor) = low;
            ++cursor;
        }
    }
    return std::bit_cast<int>(cursor - start);
}

int BigEndianPcmCodec::AccumulateSamples(void*, unsigned* sums,
                                        const unsigned char* input, int samples) {
    unsigned index = 0;
    if (samples > 0) {
        unsigned source = reinterpret_cast<unsigned>(input);
        const unsigned target = reinterpret_cast<unsigned>(sums);
        do {
            const unsigned low = Byte(source + 1u);
            const unsigned high = Byte(source);
            const unsigned sample = (high << 8) | low;
            ++source;
            const unsigned previous = Sum(target + index * 4u);
            const unsigned total = previous + sample;
            ++source;
            Sum(target + index * 4u) = total;
            ++index;
        } while (index < static_cast<unsigned>(samples));
    }
    return static_cast<int>(index);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008669d0, nfs::audio::BigEndianPcmCodec::Create);
NFS_DIAGNOSTIC_CODE(0x008669d0, nfs::audio::BigEndianPcmCodec::Create);
NFS_BIND_CODE(0x00866a00, nfs::audio::BigEndianPcmCodec::WriteSamples);
NFS_DIAGNOSTIC_CODE(0x00866a00, nfs::audio::BigEndianPcmCodec::WriteSamples);
NFS_BIND_CODE(0x00866a30, nfs::audio::BigEndianPcmCodec::AccumulateSamples);
NFS_DIAGNOSTIC_CODE(0x00866a30, nfs::audio::BigEndianPcmCodec::AccumulateSamples);
