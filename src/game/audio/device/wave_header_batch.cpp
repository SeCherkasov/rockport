#include "game/audio/device/wave_header_batch.h"
#include "platform/audio.h"
#include "core/hook.h"
#include <bit>
#include <cstdint>

namespace nfs::audio {

int WaveHeaderBatch::Prepare(WaveAudioBlock* blocks, void* device,
                             const volatile unsigned* incoming) {
    // EBP holds the initial count; direction remains a live incoming word.
    const int count = std::bit_cast<int>(static_cast<unsigned>(incoming[0]));
    unsigned address = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(blocks));
    for (int index = 0; index < count; ++index, address += sizeof(WaveAudioBlock)) {
        auto* const block = reinterpret_cast<WaveAudioBlock*>(address);
        auto* const fields = reinterpret_cast<volatile WaveAudioBlock*>(block);
        fields->data = block->samples;
        // Native 8658C2 reads direction after publishing data, before length.
        const unsigned playback = incoming[1];
        fields->bytes = 0x8c0;
        fields->flags = 0;
        fields->loops = 0;
        const unsigned refused = playback == 0
            ? platform::audio::PrepareCaptureHeader(device, block, 0x20)
            : platform::audio::PrepareOutputHeader(device, block, 0x20);
        if (refused != 0) return -1;
    }
    return 0;
}

int WaveHeaderBatch::PrepareEntry(int, int) {
    asm volatile(
        "leal 4(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i"(&WaveHeaderBatch::Prepare) : "memory");
}

} // namespace nfs::audio

NFS_BIND_CODE(0x008658a0, nfs::audio::WaveHeaderBatch::PrepareEntry);
NFS_DIAGNOSTIC_CODE(0x008658a0, nfs::audio::WaveHeaderBatch::PrepareEntry);
