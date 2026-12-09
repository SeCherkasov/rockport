#if defined(__x86_64__)
#include "game/audio/codec/codec_decoder.h"
#include "game/audio/codec/coefficient_stream.h"
#include <cstdlib>

namespace nfs::audio {
namespace { CodecNativeCopy nativeCopy; }
void SetCodecNativeCopy(CodecNativeCopy copy) { nativeCopy = copy; }
void CopyCodecSamples(void* output, const void* input, unsigned bytes) {
    if (!nativeCopy) std::abort();
    nativeCopy(output, input, bytes);
}
CodecDecoder* CodecDecoder::Reset(CodecDecoder* self) {
    self->frameRemaining = self->samplesAvailable = 0;
    self->bufferBytes = 0;
    self->tableCount = self->tableIndex = 0;
    self->detailed = self->tableFollows = 0;
    self->streamForm = 1;
    return self;
}
int CodecDecoder::Begin(CodecDecoder* self, const unsigned char* data,
                        unsigned bytes, unsigned samples) {
    if (!data || self->samplesAvailable != 0) return -1;
    self->frameRemaining = 0;
    self->samplesAvailable = __builtin_bit_cast(int, samples);
    self->bufferBytes = bytes;
    self->blockStart = data;
    if (self->streamForm == 1) self->tableFollows = *data++ == 0xee;
    CodecCoefficientStream::Prime(data, self, self->detailed);
    return 0;
}
void* CodecDecoder::Snapshot(CodecDecoder* self, void* output) {
    auto* words = static_cast<unsigned*>(output);
    words[0] = self->currentByte;
    words[1] = __builtin_bit_cast(unsigned, self->frameRemaining);
    words[2] = __builtin_bit_cast(unsigned, self->detailed);
    return output;
}
void CodecDecoder::Restore(CodecDecoder* self, const unsigned* words, unsigned) {
    self->currentByte = words[0];
    self->detailed = __builtin_bit_cast(int, words[2]);
    self->frameRemaining = __builtin_bit_cast(int, words[1]);
}
void CodecDecoder::SetTagged(CodecDecoder* self, int tagged) { self->streamForm = tagged; }
}
#else
#include "game/audio/codec/codec_decoder.h"
#include "core/hook.h"
#include "game/audio/codec/coefficient_stream.h"

namespace nfs::audio {

CodecDecoder* NFS_THISCALL CodecDecoder::Reset(CodecDecoder* decoder) {
    auto& state = *static_cast<volatile CodecDecoder*>(decoder);
    state.frameRemaining = 0;
    state.samplesAvailable = 0;
    state.bufferBytes = 0;
    state.tableCount = 0;
    state.tableIndex = 0;
    state.detailed = 0;
    state.tableFollows = 0;
    state.streamForm = 1;
    return decoder;
}

int CodecDecoder::BeginIncoming(CodecDecoder* decoder, volatile unsigned* incoming) {
    auto* data = reinterpret_cast<const unsigned char*>(incoming[0]);
    if (data == nullptr) return -1;
    auto& state = *static_cast<volatile CodecDecoder*>(decoder);
    if (state.samplesAvailable != 0) return -1;
    state.frameRemaining = 0;
    const bool tagged = state.streamForm == 1;
    const unsigned samples = incoming[2];
    state.samplesAvailable = __builtin_bit_cast(int, samples);
    const unsigned bytes = incoming[1];
    const int detailed = state.detailed;
    state.bufferBytes = bytes;
    state.blockStart = data;
    if (tagged) {
        state.tableFollows = *reinterpret_cast<const volatile unsigned char*>(data) == 0xee;
        data = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned>(data) + 1u);
    }
    CodecCoefficientStream::Prime(data, decoder, detailed);
    return 0;
}

void* NFS_THISCALL CodecDecoder::Snapshot(CodecDecoder* decoder, void* output) {
    auto& state = *static_cast<volatile CodecDecoder*>(decoder);
    const unsigned window = state.currentByte;
    const unsigned detail = __builtin_bit_cast(unsigned, state.detailed);
    const unsigned remaining = __builtin_bit_cast(unsigned, state.frameRemaining);
    auto* const words = static_cast<volatile unsigned*>(output);
    words[0] = window;
    words[1] = remaining;
    words[2] = detail;
    return output;
}

void NFS_THISCALL CodecDecoder::Restore(CodecDecoder* decoder,
                                      const unsigned* source, unsigned) {
    auto& state = *static_cast<volatile CodecDecoder*>(decoder);
    const auto* const words = static_cast<const volatile unsigned*>(source);
    state.currentByte = words[0];
    state.detailed = __builtin_bit_cast(int, words[2]);
    state.frameRemaining = __builtin_bit_cast(int, words[1]);
}

void NFS_THISCALL CodecDecoder::SetTagged(CodecDecoder* decoder, int value) {
    static_cast<volatile CodecDecoder*>(decoder)->streamForm = value;
}

// Begin reads its later formals after publishing frame/availability state.
// Borrow their physical cells, including when that state aliases the packet.
int __attribute__((naked)) NFS_THISCALL CodecDecoder::Begin(
    CodecDecoder*, const unsigned char*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&BeginIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00828773, nfs::audio::CodecDecoder::Reset);
NFS_DIAGNOSTIC_CODE(0x00828773, nfs::audio::CodecDecoder::Reset);
NFS_BIND_CODE(0x008287ae, nfs::audio::CodecDecoder::Begin);
NFS_DIAGNOSTIC_CODE(0x008287ae, nfs::audio::CodecDecoder::Begin);
NFS_BIND_CODE(0x0082880f, nfs::audio::CodecDecoder::Snapshot);
NFS_DIAGNOSTIC_CODE(0x0082880f, nfs::audio::CodecDecoder::Snapshot);
NFS_BIND_CODE(0x00828840, nfs::audio::CodecDecoder::Restore);
NFS_DIAGNOSTIC_CODE(0x00828840, nfs::audio::CodecDecoder::Restore);
NFS_BIND_CODE(0x0082885e, nfs::audio::CodecDecoder::SetTagged);
NFS_DIAGNOSTIC_CODE(0x0082885e, nfs::audio::CodecDecoder::SetTagged);

#endif
