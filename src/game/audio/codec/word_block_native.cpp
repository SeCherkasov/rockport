#if defined(__x86_64__)
#include "game/audio/codec/word_block_decoder.h"
#include "game/audio/codec/word_block_transform.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <xmmintrin.h>
namespace nfs::audio {
namespace {
using Address = std::uintptr_t;
using Word = unsigned __attribute__((may_alias));
using Sample = float __attribute__((may_alias));
volatile Word& Bits(Address address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Sample& At(Address address) { return *reinterpret_cast<volatile Sample*>(address); }
unsigned Byte(Address address) { return *reinterpret_cast<const volatile unsigned char*>(address); }
int Signed(unsigned word) { return std::bit_cast<int>(word); }
Address AddressOf(const volatile void* pointer) { return reinterpret_cast<Address>(pointer); }
struct Tables {
    float values[264];
    unsigned char tail[8];
};
constexpr Tables MakeTables() {
    Tables result{{0.0f, 0.9375f, 1.796875f, 1.53125f, 0.0f, 0.0f, -0.8125f, -0.859375f}, {}};
    for (unsigned row = 0; row <= 12; ++row)
        for (unsigned nibble = 0; nibble < 16; ++nibble) {
            const int value = int(nibble) - (nibble >= 8 ? 16 : 0);
            result.values[8 + row * 16 + nibble] = float(value * (1 << (12 - row)));
        }
    return result;
}
constinit volatile Tables tables = MakeTables();
Address Predictor(unsigned base, unsigned index) { return AddressOf(&tables.values[base + index]); }
Address Row(unsigned index) { return AddressOf(&tables.values[8 + index * 16]); }
int Half(Address cursor) { return int(std::bit_cast<short>(static_cast<unsigned short>((Byte(cursor) << 8) | Byte(cursor + 1)))); }
__m128 Load(Address address) { return _mm_load_ss(reinterpret_cast<const float*>(address)); }
void Store(Address address, __m128 value) { _mm_store_ss(reinterpret_cast<float*>(address), value); }
void Seed(volatile WordBlockTransform& state, Address& cursor, Address& output) {
    output = state.output;
    const unsigned last = state.last, previous = state.previous;
    Bits(output - 4) = last;
    Bits(output - 8) = previous;
    cursor = state.source;
}
template<class Real> void WideBlock(volatile WordBlockTransform& state, Address& cursor, Address& output) {
    const unsigned predictor = Byte(cursor) >> 4;
    const math::Calculation k1 = At(Predictor(4, predictor)), k0 = At(Predictor(0, predictor));
    const Address row = Row(Byte(cursor) & 15);
    unsigned high = Byte(cursor + 1) >> 4;
    const Address nextCursor = cursor + 15, nextOutput = output + 112;
    for (unsigned index = 0; index != 14; ++index) {
        const Address slot = output + index * 8;
        const math::Calculation last = At(slot - 4), previous = At(slot - 8), value = At(row + high * 4);
        const auto early = math::RoundCalculation<Real>(math::RoundCalculation<Real>(last * k0) + value);
        const auto first = math::RoundCalculation<Real>(math::RoundCalculation<Real>(previous * k1) + early);
        const unsigned low = Byte(cursor + 1 + index) & 15;
        At(slot) = float(first);
        const math::Calculation rounded = At(slot), prior = At(slot - 4), nextValue = At(row + low * 4);
        const auto late = math::RoundCalculation<Real>(math::RoundCalculation<Real>(rounded * k0) + nextValue);
        const auto second = math::RoundCalculation<Real>(math::RoundCalculation<Real>(prior * k1) + late);
        high = Byte(cursor + 2 + index) >> 4;
        At(slot + 4) = float(second);
    }
    cursor = nextCursor;
    output = nextOutput;
    state.last = Bits(output - 4);
    state.previous = Bits(output - 8);
    state.output = output;
    state.source = cursor;
}
void CopySample(Address destination, Address source) {
    unsigned word = Bits(source);
    if ((word & 0x7f800000u) == 0x7f800000u && (word & 0x007fffffu)) word |= 0x00400000u;
    Bits(destination) = word;
}
}
static_assert(offsetof(WordBlockDecoder, history) - offsetof(WordBlockDecoder, request) == offsetof(WordBlockTransform, last));
static_assert(offsetof(WordBlockDecoder, source) - offsetof(WordBlockDecoder, request) == offsetof(WordBlockTransform, source));
static_assert(offsetof(WordBlockDecoder, output) - offsetof(WordBlockDecoder, request) == offsetof(WordBlockTransform, output));
void WordBlockTransform::ReadLiteral(void* request) {
    auto& state = *static_cast<volatile WordBlockTransform*>(request);
    Address cursor = state.source;
    if (Byte(cursor) != 0xee) return;
    state.source = ++cursor;
    const int last = Half(cursor); cursor += 2; state.source = cursor;
    state.last = std::bit_cast<unsigned>(float(last));
    const int previous = Half(cursor); cursor += 2; state.source = cursor;
    state.previous = std::bit_cast<unsigned>(float(previous));
    for (unsigned left = 28; left; --left) {
        const Address source = state.source;
        const int value = Half(source);
        const Address destination = state.output;
        At(destination) = float(value);
        state.output = state.output + 4;
        state.source = state.source + 2;
    }
}
void WordBlockTransform::DecodeWide(void* request) {
    math::WithPrecision([&]<class Real>() {
        auto& state = *static_cast<volatile WordBlockTransform*>(request);
        Address cursor, output;
        Seed(state, cursor, output);
        for (;;) {
            if (Signed(state.remaining) <= 0) return;
            state.remaining = state.remaining - 28;
            if (Byte(cursor) == 0xee) { ReadLiteral(request); Seed(state, cursor, output); }
            else WideBlock<Real>(state, cursor, output);
        }
    });
}
void WordBlockTransform::DecodeSingle(void* request) {
    auto& state = *static_cast<volatile WordBlockTransform*>(request);
    Address cursor = state.source, output = state.output;
    __m128 last = Load(AddressOf(&state.last)), previous = Load(AddressOf(&state.previous));
    while (Signed(state.remaining) > 0) {
        state.remaining = state.remaining - 28;
        if (Byte(cursor) == 0xee) {
            ReadLiteral(request);
            last = Load(AddressOf(&state.last)); previous = Load(AddressOf(&state.previous));
            cursor = state.source; output = state.output;
            continue;
        }
        const unsigned predictor = Byte(cursor) >> 4;
        const Address row = Row(Byte(cursor) & 15);
        for (unsigned index = 0; index != 14; ++index) {
            auto first = _mm_mul_ss(last, Load(Predictor(0, predictor)));
            const unsigned high = Byte(cursor + 1 + index) >> 4;
            const auto prior = _mm_mul_ss(previous, Load(Predictor(4, predictor)));
            first = _mm_add_ss(first, Load(row + high * 4));
            const auto lastTerm = _mm_mul_ss(last, Load(Predictor(4, predictor)));
            first = _mm_add_ss(first, prior);
            const Address slot = output + index * 8;
            Store(slot, first);
            const unsigned low = Byte(cursor + 1 + index) & 15;
            auto second = _mm_mul_ss(first, Load(Predictor(0, predictor)));
            second = _mm_add_ss(second, Load(row + low * 4));
            second = _mm_add_ss(second, lastTerm);
            Store(slot + 4, second);
            previous = first; last = second;
        }
        output += 112; cursor += 15;
        Store(AddressOf(&state.last), last); Store(AddressOf(&state.previous), previous);
        state.output = output; state.source = cursor;
    }
}
WordBlockDecoder* WordBlockDecoder::Reset(void* decoder) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    state.history[0] = 0; state.encodedBytes = 0; state.history[1] = 0;
    state.remaining = 0; state.windowRemaining = 0;
    // SSE is mandatory on the native AMD64 targets, matching the original
    // CPU-feature branch when its SSE-support bit is set.
    state.step = WordBlockTransform::DecodeSingle;
    return static_cast<WordBlockDecoder*>(decoder);
}
int WordBlockDecoder::Attach(void* decoder, void* source, unsigned bytes, unsigned samples) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    if (!source || state.remaining) return -1;
    state.remaining = samples; state.source = AddressOf(source); state.encodedBytes = bytes;
    return 0;
}
void* WordBlockDecoder::Snapshot(void* decoder, void* destination) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    const unsigned first = state.history[0], second = state.history[1];
    const Address out = AddressOf(destination);
    Bits(out) = first; Bits(out + 4) = second;
    return destination;
}
unsigned WordBlockDecoder::Restore(void* decoder, const unsigned* source) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    state.history[0] = Bits(AddressOf(source));
    const unsigned second = Bits(AddressOf(source) + 4); state.history[1] = second;
    return second;
}
unsigned WordBlockDecoder::DrainWindow(unsigned allowed) {
    auto& state = *static_cast<volatile WordBlockDecoder*>(this);
    unsigned windowed = state.windowRemaining;
    if (!windowed) return 0;
    if (Signed(windowed) > Signed(allowed)) windowed = allowed;
    if (Signed(windowed) > 0) {
        unsigned left = windowed;
        do {
            const Address source = state.windowCursor;
            const unsigned value = Bits(source);
            const Address destination = state.output;
            Bits(destination) = value;
            state.output = state.output + 4; state.windowCursor = state.windowCursor + 4;
        } while (--left);
    }
    state.remaining = state.remaining - windowed; state.windowRemaining = state.windowRemaining - windowed;
    return windowed;
}
void WordBlockDecoder::RunBlock() { auto& state = *static_cast<volatile WordBlockDecoder*>(this); const auto step = state.step; step(&request); }
int WordBlockDecoder::Pull(void* decoder, unsigned** destination, int wanted) {
    auto* self = static_cast<WordBlockDecoder*>(decoder);
    auto& state = *static_cast<volatile WordBlockDecoder*>(decoder);
    state.output = AddressOf(*destination);
    unsigned allowed = state.remaining;
    if (!allowed) return 0;
    if (wanted < Signed(allowed)) allowed = std::bit_cast<unsigned>(wanted);
    unsigned delivered = self->DrainWindow(allowed);
    allowed -= delivered;
    const unsigned whole = std::bit_cast<unsigned>((Signed(allowed) / 28) * 28);
    state.request = whole;
    unsigned tail = allowed - whole;
    if (Signed(whole) > 0) { self->RunBlock(); state.remaining = state.remaining - whole; delivered += whole; }
    if (Signed(tail) > 0) {
        const Address output = state.output;
        state.output = AddressOf(self->staging); state.request = tail;
        self->RunBlock();
        const unsigned produced = state.request;
        state.remaining = state.remaining - tail;
        const Address cursor = state.output;
        state.windowRemaining = 0u - produced;
        // The original adds a wrapped signed block residue to this pointer.
        state.windowCursor = cursor + static_cast<std::intptr_t>(Signed(produced)) * 4;
        state.output = cursor - 112;
        for (unsigned i = 0; Signed(i) < Signed(tail); ++i) CopySample(output + i * 4, state.output + i * 4);
        delivered += tail;
    }
    if (Signed(state.remaining) <= 0) state.windowRemaining = 0;
    return Signed(delivered);
}
}
#endif
