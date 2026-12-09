#if defined(__x86_64__)
#include "game/audio/codec/codec_decoder.h"
#include "game/audio/codec/frame_decoder.h"
namespace nfs::audio {
void CodecDecoder::ConsumeTableBlock() {
    const unsigned char* block = byteCursor - 1;
    blockStart = block;
    if (tableFollows) {
        tableIndex = __builtin_bit_cast(short, static_cast<unsigned short>((block[0] << 8) | block[1]));
        tableCount = __builtin_bit_cast(short, static_cast<unsigned short>((block[2] << 8) | block[3]));
        blockStart = block + 4 + static_cast<int>(tableCount) * 2;
        byteCursor = blockStart + 1;
        const unsigned char* source = block + 4;
        float* target = output + tableIndex;
        for (int i = 0; i < tableCount; ++i) {
            const short value = __builtin_bit_cast(short, static_cast<unsigned short>((source[0] << 8) | source[1]));
            *target++ = static_cast<float>(value);
            source += 2;
        }
        tableFollows = 0;
    }
    if (*blockStart == 0xee) tableFollows = 1;
    bitCount = 8;
    currentByte = *byteCursor++;
}
int CodecDecoder::TakeSamples(CodecDecoder* self, unsigned** cursor, int wanted) {
    if (self->samplesAvailable == 0) return 0;
    self->copyDestination = reinterpret_cast<unsigned char*>(*cursor);
    const int taken = wanted < self->samplesAvailable ? wanted : self->samplesAvailable;
    int remaining = taken;
    int chunk = self->frameRemaining;
    while (remaining > 0) {
        if (remaining < chunk) chunk = remaining;
        const unsigned bytes = static_cast<unsigned>(chunk) * 4;
        CopyCodecSamples(self->copyDestination, self->output + 432 - self->frameRemaining, bytes);
        remaining -= chunk;
        self->frameRemaining -= chunk;
        self->copyDestination += bytes;
        if (remaining <= 0) break;
        CodecFrameDecoder::Decode(self);
        chunk = self->frameRemaining = 432;
        if (self->streamForm == 1) self->ConsumeTableBlock();
    }
    self->samplesAvailable -= taken;
    return taken;
}
}
#else
#include "game/audio/codec/codec_decoder.h"
#include "game/audio/device/sound_profile_tables.h"
#include "game/audio/codec/frame_decoder.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
}

void CodecDecoder::ConsumeTableBlock(volatile unsigned* incoming) {
    auto& state = *static_cast<volatile CodecDecoder*>(this);
    const unsigned block = reinterpret_cast<unsigned>(state.byteCursor) - 1u;
    const bool follows = state.tableFollows != 0;
    state.blockStart = reinterpret_cast<const unsigned char*>(block);
    if (follows) {
        const unsigned countAddress = reinterpret_cast<unsigned>(&tableCount);
        const unsigned indexAddress = reinterpret_cast<unsigned>(&tableIndex);
        At<unsigned char>(indexAddress) = At<unsigned char>(block + 1u);
        At<unsigned char>(indexAddress + 1u) = At<unsigned char>(block);
        At<unsigned char>(countAddress) = At<unsigned char>(block + 3u);
        At<unsigned char>(countAddress + 1u) = At<unsigned char>(block + 2u);
        const short count = state.tableCount;
        const unsigned next = reinterpret_cast<unsigned>(state.blockStart) +
                              (static_cast<unsigned>(static_cast<int>(count)) << 1) + 4u;
        state.byteCursor = reinterpret_cast<const unsigned char*>(next);
        state.blockStart = reinterpret_cast<const unsigned char*>(next);
        const short index = state.tableIndex;
        state.byteCursor = reinterpret_cast<const unsigned char*>(
            reinterpret_cast<unsigned>(state.byteCursor) + 1u);
        unsigned target = reinterpret_cast<unsigned>(this) + 0x684u +
                          (static_cast<unsigned>(static_cast<int>(index)) << 2);
        unsigned source = block + 4u;
        unsigned i = 0;
        if (count > 0) {
            do {
                // The native conversion scratch is the high half of the
                // original cursor-pointer formal, not a private short.
                const unsigned scratch = reinterpret_cast<unsigned>(incoming) + 2u;
                At<unsigned char>(scratch) = At<unsigned char>(source + 1u);
                At<unsigned char>(scratch + 1u) = At<unsigned char>(source);
                const int value = At<short>(scratch);
                At<float>(target) = static_cast<float>(value);
                target += 4u;
                source += 2u;
                ++i;
            } while (__builtin_bit_cast(short, static_cast<unsigned short>(i)) < state.tableCount);
        }
        state.tableFollows = 0;
    }
    const unsigned marker = reinterpret_cast<unsigned>(state.blockStart);
    if (At<unsigned char>(marker) == 0xee) state.tableFollows = 1;
    const unsigned bits = reinterpret_cast<unsigned>(state.byteCursor);
    state.bitCount = 8;
    const unsigned byte = At<unsigned char>(bits);
    state.currentByte = byte;
    state.byteCursor = reinterpret_cast<const unsigned char*>(bits + 1u);
}

int CodecDecoder::TakeIncoming(CodecDecoder* decoder, volatile unsigned* incoming) {
    auto& state = *static_cast<volatile CodecDecoder*>(decoder);
    const int available = state.samplesAvailable;
    int chunk = state.frameRemaining;
    if (available == 0) return 0;
    const unsigned cursor = incoming[0];
    state.copyDestination = At<unsigned>(cursor);
    const int wanted = Signed(incoming[1]);
    const int taken = wanted < available ? wanted : available;
    incoming[1] = Word(taken);
    if (taken > 0) {
        for (;;) {
            if (Signed(incoming[1]) < chunk) chunk = Signed(incoming[1]);
            const unsigned bytes = Word(chunk) << 2;
            const unsigned source = reinterpret_cast<unsigned>(decoder) +
                                    ((0x351u - Word(state.frameRemaining)) << 2);
            const unsigned destination = state.copyDestination;
            const auto copy = static_cast<CodecCopyCallback volatile&>(SoundProfileState().copyCallback);
            copy(reinterpret_cast<void*>(destination), reinterpret_cast<const void*>(source), bytes);
            incoming[1] = incoming[1] - Word(chunk);
            state.frameRemaining = Signed(Word(state.frameRemaining) - Word(chunk));
            state.copyDestination = state.copyDestination + bytes;
            if (Signed(incoming[1]) <= 0) break;
            CodecFrameDecoder::Decode(decoder);
            const int form = state.streamForm;
            chunk = 0x1b0;
            state.frameRemaining = 0x1b0;
            if (form == 1) decoder->ConsumeTableBlock(incoming);
        }
    }
    state.samplesAvailable = Signed(Word(state.samplesAvailable) - Word(taken));
    return taken;
}

int __attribute__((naked)) NFS_THISCALL CodecDecoder::TakeSamples(
    CodecDecoder*, unsigned**, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&TakeIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00828976, nfs::audio::CodecDecoder::TakeSamples);
NFS_DIAGNOSTIC_CODE(0x00828976, nfs::audio::CodecDecoder::TakeSamples);

#endif
