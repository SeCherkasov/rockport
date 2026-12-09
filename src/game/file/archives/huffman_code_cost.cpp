#include "game/file/archives/huffman_code_cost.h"
#include "game/file/archives/huffman_encoder.h"
#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) HuffmanCodeCostArguments {
    void* context;
    unsigned value;
    unsigned radixOrCost;
};
static_assert(sizeof(HuffmanCodeCostArguments) == 12);
static_assert(offsetof(HuffmanCodeCostArguments, radixOrCost) == 8);
namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);
typedef unsigned __attribute__((may_alias)) CostWord;
unsigned ReadWord(void* context, unsigned field, unsigned index = 0) {
    const Address address = reinterpret_cast<Address>(context) + field + index * 4u;
    return *reinterpret_cast<const volatile CostWord*>(address);
}
unsigned EscapeStart(void* context) {
    return ReadWord(context, offsetof(HuffmanEncoderState, escapeStart));
}
int Signed(unsigned value) { return std::bit_cast<int>(value); }
unsigned Bits(int value) { return std::bit_cast<unsigned>(value); }

int LiteralCost(void* context, unsigned value) {
    const unsigned escape = EscapeStart(context);
    const unsigned classBits = ReadWord(context,
        offsetof(HuffmanEncoderState, classBits), value);
    const unsigned width = ReadWord(context,
        offsetof(HuffmanEncoderState, widths), escape);
    return Signed(width + classBits * 2u + 3u);
}
} // namespace

__attribute__((noipa)) int HuffmanCodeCost::EvaluateIncoming(
    volatile HuffmanCodeCostArguments& incoming) {
    const unsigned radix = incoming.radixOrCost;
    if (radix == 0) {
        const unsigned value = incoming.value;
        if (value == 0) return 0;
        if (value >= 252u) return 20;
        void* const context = incoming.context;
        return LiteralCost(context, value);
    }

    const unsigned value = incoming.value;
    void* const context = incoming.context;
    const int plain = Evaluate(context, value, radix - 1u);
    const unsigned level = EscapeStart(context) + radix;
    const unsigned frequency = ReadWord(context,
        offsetof(HuffmanEncoderState, counts), level);
    // Native publishes the plain result only after this frequency read.
    incoming.radixOrCost = Bits(plain);
    if (frequency == 0) return plain;

    const unsigned quotient = value / radix;
    const unsigned remainder = value - quotient * radix;
    const int remainderCost = Evaluate(context, remainder, radix - 1u);
    const unsigned freshLevel = EscapeStart(context) + radix;
    const unsigned width = ReadWord(context,
        offsetof(HuffmanEncoderState, widths), freshLevel);
    const int freshPlain = Signed(incoming.radixOrCost);
    const int split = Signed(Bits(remainderCost) + width * quotient);
    return split < freshPlain ? split : freshPlain;
}
} // namespace nfs::file
