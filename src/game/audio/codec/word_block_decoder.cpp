#if defined(__i386__)
#include "game/audio/codec/word_block_decoder.h"
#include "game/audio/codec/word_block_transform.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

namespace {
using RawWord = unsigned __attribute__((may_alias));
using Sample = float __attribute__((may_alias));
volatile RawWord& WordAt(unsigned address) {
    return *reinterpret_cast<volatile RawWord*>(address);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }

// The tail uses native FLD32/FSTP32, which also quiets a signalling NaN.
// The window drain above it is a raw DWORD move and stays a separate stage.
void CopySample(unsigned destination, unsigned source) {
    auto& to = *reinterpret_cast<volatile Sample*>(destination);
    auto& from = *reinterpret_cast<const volatile Sample*>(source);
    asm volatile("flds %1\n\tfstps %0" : "=m"(to) : "m"(from) : "st", "memory");
}
} // namespace

WordBlockDecoder* NFS_THISCALL WordBlockDecoder::Reset(void* decoder) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    state.history[0] = 0;
    state.encodedBytes = 0;
    state.history[1] = 0;
    state.remaining = 0;
    state.windowRemaining = 0;
    const unsigned flags = *reinterpret_cast<const volatile unsigned char*>(
        NFS_AT(bss_009C2540));
    state.step = (flags & 2u) != 0 ? &WordBlockTransform::DecodeSingle : &WordBlockTransform::DecodeWide;
    return static_cast<WordBlockDecoder*>(decoder);
}

__attribute__((noipa)) int WordBlockDecoder::AttachIncoming(WordBlockDecoder* decoder,
                                     volatile unsigned* incoming) {
    const unsigned source = incoming[0];
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    if (source == 0 || state.remaining != 0) return -1;
    const unsigned samples = incoming[2];
    state.remaining = samples;
    const unsigned bytes = incoming[1];
    state.source = source;
    state.encodedBytes = bytes;
    return 0;
}

void* NFS_THISCALL WordBlockDecoder::Snapshot(void* decoder, void* destination) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    const unsigned first = state.history[0];
    const unsigned second = state.history[1];
    const unsigned out = reinterpret_cast<unsigned>(destination);
    WordAt(out) = first;
    WordAt(out + 4u) = second;
    return destination;
}

unsigned NFS_THISCALL WordBlockDecoder::Restore(void* decoder,
                                               const unsigned* source) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    const unsigned input = reinterpret_cast<unsigned>(source);
    state.history[0] = WordAt(input);
    const unsigned second = WordAt(input + 4u);
    state.history[1] = second;
    return second;
}

unsigned WordBlockDecoder::DrainWindow(unsigned allowed) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(this);
    unsigned windowed = state.windowRemaining;
    if (windowed == 0) return 0;
    if (Signed(windowed) > Signed(allowed)) windowed = allowed;
    if (Signed(windowed) > 0) {
        unsigned left = windowed;
        do {
            const unsigned source = state.windowCursor;
            const unsigned value = WordAt(source);
            const unsigned destination = state.output;
            WordAt(destination) = value;
            state.output = state.output + 4u;
            state.windowCursor = state.windowCursor + 4u;
        } while (--left != 0);
    }
    // Native accounting also runs for a negative selected window count.
    state.remaining = state.remaining - windowed;
    state.windowRemaining = state.windowRemaining - windowed;
    return windowed;
}

void WordBlockDecoder::RunBlock() {
    auto& state = *static_cast<volatile WordBlockDecoder*>(this);
    const auto step = state.step;
    step(&request);
}

unsigned WordBlockDecoder::DecodeWhole(volatile unsigned* incoming,
                                       unsigned allowed) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(this);
    const unsigned whole = Word((Signed(allowed) / 28) * 28);
    state.request = whole;
    incoming[1] = allowed - whole;
    if (Signed(whole) > 0) {
        RunBlock();
        state.remaining = state.remaining - whole;
        return whole;
    }
    return 0;
}

unsigned WordBlockDecoder::DecodeTail(volatile unsigned* incoming,
                                      unsigned wanted) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(this);
    const unsigned output = state.output;
    state.output = reinterpret_cast<unsigned>(staging);
    state.request = wanted;
    RunBlock();
    const unsigned produced = state.request;
    // The callback can change the original wanted cell independently of request.
    const unsigned tail = incoming[1];
    state.remaining = state.remaining - tail;
    const unsigned cursor = state.output;
    const unsigned nextWindow = cursor + (produced << 2);
    state.windowRemaining = 0u - produced;
    state.windowCursor = nextWindow;
    state.output = cursor - 0x70u;
    for (unsigned index = 0; Signed(index) < Signed(tail); ++index) {
        const unsigned source = state.output;
        CopySample(output + (index << 2), source + (index << 2));
    }
    return tail;
}

__attribute__((noipa)) int WordBlockDecoder::PullIncoming(WordBlockDecoder* decoder,
                                   volatile unsigned* incoming) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    const unsigned destinationCell = incoming[0];
    const unsigned output = WordAt(destinationCell);
    unsigned allowed = state.remaining;
    state.output = output;
    if (allowed == 0) return 0;
    const unsigned wanted = incoming[1];
    if (Signed(wanted) < Signed(allowed)) allowed = wanted;
    unsigned delivered = decoder->DrainWindow(allowed);
    allowed -= delivered;
    delivered += decoder->DecodeWhole(incoming, allowed);
    const unsigned tail = incoming[1];
    if (Signed(tail) > 0) delivered += decoder->DecodeTail(incoming, tail);
    if (Signed(state.remaining) <= 0) state.windowRemaining = 0;
    return Signed(delivered);
}

int __attribute__((naked, noipa)) NFS_THISCALL WordBlockDecoder::Attach(
    void*, void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&AttachIncoming));
}

int __attribute__((naked, noipa)) NFS_THISCALL WordBlockDecoder::Pull(
    void*, unsigned**, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&PullIncoming));
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00828b03, nfs::audio::WordBlockDecoder::Attach);
NFS_DIAGNOSTIC_CODE(0x00828b03, nfs::audio::WordBlockDecoder::Attach);
NFS_BIND_CODE(0x00828b2f, nfs::audio::WordBlockDecoder::Pull);
NFS_DIAGNOSTIC_CODE(0x00828b2f, nfs::audio::WordBlockDecoder::Pull);
NFS_BIND_CODE(0x00828c2a, nfs::audio::WordBlockDecoder::Snapshot);
NFS_DIAGNOSTIC_CODE(0x00828c2a, nfs::audio::WordBlockDecoder::Snapshot);
NFS_BIND_CODE(0x00828c53, nfs::audio::WordBlockDecoder::Restore);
NFS_DIAGNOSTIC_CODE(0x00828c53, nfs::audio::WordBlockDecoder::Restore);
NFS_BIND_CODE(0x00828ed3, nfs::audio::WordBlockDecoder::Reset);
NFS_DIAGNOSTIC_CODE(0x00828ed3, nfs::audio::WordBlockDecoder::Reset);

#endif
