#include "game/audio/streams/time_stretch_block_processor.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* CopyBlock_819670(void* destination, const void* source, unsigned bytes);

namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Bits(int value) { return static_cast<unsigned>(value); }
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template<class T> T* Pointer(unsigned address) { return reinterpret_cast<T*>(address); }
volatile Word& Cell(unsigned address) { return *Pointer<volatile Word>(address); }
volatile Float& FloatCell(unsigned address) { return *Pointer<volatile Float>(address); }
long double Magnitude(long double value) {
    const float zero = FloatCell(NFS_AT(sharedFloatZero));
    return value < zero ? -value : value;
}
void PublishRounded(unsigned destination, long double value) {
    // FST preserves the wide product used by the scale>=1 candidate. The
    // destination is an observable caller word, not an internal spill slot.
    asm volatile("fsts %0" : "=m"(FloatCell(destination)) : "t"(value) : "memory");
}
unsigned Overlap(TimeStretchStreamState* state) { return Address(state) + 0x838u; }
} // namespace

int TimeStretchBlockProcessor::QuantizeShift(float* error, unsigned char** cursor,
                                            volatile unsigned* arguments) {
    const float scaleForBranch = FloatCell(Address(arguments + 1));
    const bool smallScale = scaleForBranch < FloatCell(NFS_AT(sharedUnitAndBaseInterface));
    const int step = Signed(arguments[0]);
    const long double stepWide = static_cast<long double>(step);
    const float scaleForProduct = FloatCell(Address(arguments + 1));
    const long double product = static_cast<long double>(scaleForProduct) * stepWide;
    const unsigned source = Cell(Address(cursor));
    const unsigned delta = *Pointer<const volatile unsigned char>(source);
    const int half = Signed(Bits(step / 2) + delta);

    PublishRounded(Address(arguments), product);
    long double single;
    if (smallScale) {
        const long double firstSum = stepWide + FloatCell(Address(error));
        arguments[1] = Bits(step) * 2u - Bits(half);
        single = firstSum - FloatCell(Address(arguments));
    } else {
        arguments[1] = Bits(half) + Bits(step);
        single = (stepWide + FloatCell(Address(error))) - product;
    }
    const int alternative = Signed(arguments[1]);
    const long double otherSum = static_cast<long double>(alternative) + FloatCell(Address(error));
    const long double roundedProduct = FloatCell(Address(arguments));
    const long double other = smallScale
        ? otherSum - (roundedProduct + roundedProduct)
        : otherSum - roundedProduct;
    FloatCell(Address(arguments)) = static_cast<float>(other);
    const long double singleMagnitude = Magnitude(single);
    const long double otherMagnitude = Magnitude(FloatCell(Address(arguments)));
    const bool takeSingle = singleMagnitude < otherMagnitude;

    if (smallScale) {
        if (takeSingle) {
            Cell(Address(cursor)) = source + 1u;
            FloatCell(Address(error)) = static_cast<float>(single);
            return 0;
        }
        // This branch captures the alternative word before publishing cursor.
        const unsigned otherWord = arguments[0];
        Cell(Address(cursor)) = source + 2u;
        Cell(Address(error)) = otherWord;
        return Signed(0u - Bits(half));
    }
    // Here native publishes the cursor before rereading the alternative word.
    Cell(Address(cursor)) = source + 1u;
    if (takeSingle) {
        FloatCell(Address(error)) = static_cast<float>(single);
        return 0;
    }
    Cell(Address(error)) = arguments[0];
    return half;
}

void TimeStretchBlockProcessor::Splice(TimeStretchStreamState* state, int shift,
                                      volatile unsigned& cursorAddress) {
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    unsigned first;
    unsigned next;
    if (node.tailCount > 0) {
        first = Address(state) + 0x40u;
        next = Cell(cursorAddress);
    } else {
        first = Cell(cursorAddress);
        next = first + (Bits(node.blockSize) << 2);
    }
    if (shift == 0) {
        const unsigned bytes = Bits(node.blockSize) << 2;
        CopyBlock_819670(Pointer<void>(Overlap(state)), Pointer<const void>(first), bytes);
        const unsigned block = Bits(node.blockSize);
        node.inputAvailable = Signed(Bits(node.inputAvailable) - block);
        node.outputAvailable = Signed(block);
        Cell(cursorAddress) = next;
    } else if (shift > 0) {
        CopyBlock_819670(Pointer<void>(Overlap(state)), Pointer<const void>(first), Bits(shift) << 2);
        const int blockForFade = node.blockSize;
        CrossfadeOverlap(0, 0, shift, Pointer<const float>(first), Pointer<const float>(next),
            Pointer<float>(Overlap(state) + (Bits(shift) << 2)), blockForFade);
        const unsigned block = Bits(node.blockSize);
        node.inputAvailable = Signed(Bits(node.inputAvailable) - block);
        node.outputAvailable = Signed(block + Bits(shift));
        Cell(cursorAddress) = next;
    } else {
        const int blockForFade = node.blockSize;
        CrossfadeOverlap(0, 0, shift, Pointer<const float>(first), Pointer<const float>(next),
                        Pointer<float>(Overlap(state)), blockForFade);
        const unsigned blockForCopy = Bits(node.blockSize);
        CopyBlock_819670(Pointer<void>(Overlap(state) + (blockForCopy << 2)),
            Pointer<const void>(next - (Bits(shift) << 2)), (blockForCopy + Bits(shift)) << 2);
        const unsigned block = Bits(node.blockSize);
        node.inputAvailable = Signed(Bits(node.inputAvailable) - block * 2u);
        node.outputAvailable = Signed(block * 2u + Bits(shift));
        Cell(cursorAddress) = next + (block << 2);
    }
    node.tailCount = 0;
    node.unk_3c = 0;
}

int TimeStretchBlockProcessor::TakeOverlap(TimeStretchStreamState* state,
    unsigned char** output, volatile unsigned& wantedAddress) {
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    const unsigned position = node.unk_3c;
    const unsigned destination = Cell(Address(output));
    const unsigned source = Overlap(state) + (position << 2);
    const int wanted = Signed(Cell(wantedAddress));
    int count = node.outputAvailable;
    if (wanted <= count) count = wanted;
    CopyBlock_819670(Pointer<void>(destination), Pointer<const void>(source), Bits(count) << 2);
    node.unk_3c = node.unk_3c + Bits(count);
    node.outputAvailable = Signed(Bits(node.outputAvailable) - Bits(count));
    const unsigned wantedPointer = wantedAddress;
    Cell(wantedPointer) = Cell(wantedPointer) - Bits(count);
    Cell(Address(output)) = Cell(Address(output)) + (Bits(count) << 2);
    return count;
}

int TimeStretchBlockProcessor::RequiredInputIncoming(volatile unsigned* arguments) {
    const int wanted = Signed(arguments[1]);
    auto* const state = Pointer<TimeStretchStreamState>(arguments[0]);
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    const int ready = node.outputAvailable;
    if (wanted <= ready) return 0;
    int excess = Signed(Bits(wanted) - Bits(ready));
    arguments[0] = Bits(node.inputAvailable);
    volatile Word cursor = Address(node.cursor);
    volatile Word error = Cell(Address(state) + 0x28u);
    arguments[1] = 0;
    unsigned total = 0;
    if (excess > 0) {
        int shift = 0;
        for (;;) {
            const int block = node.blockSize;
            if (Signed(arguments[0]) < block) break;
            if (Signed(arguments[0]) < Signed(Bits(block) * 2u)) {
                shift = 0;
            } else {
                const unsigned scale = Cell(Address(state) + 0x24u);
                volatile unsigned quantizerWords[2] = {Bits(block), scale};
                shift = QuantizeShift(Pointer<float>(Address(&error)),
                    Pointer<unsigned char*>(Address(&cursor)), quantizerWords);
            }
            const unsigned blockAfter = Bits(node.blockSize);
            const unsigned length = shift < 0 ? blockAfter * 2u : blockAfter;
            arguments[1] = arguments[1] + length;
            arguments[0] = arguments[0] - length;
            const int used = Signed(length + Bits(shift));
            if (excess <= used) { excess = 0; break; }
            excess = Signed(Bits(excess) - Bits(used));
            if (excess <= 0) break;
        }
        total = arguments[1];
        if (shift > 0) total += Bits(node.blockSize);
        if (excess > 0) {
            const int remaining = Signed(arguments[0]);
            total += Bits(excess > remaining ? remaining : excess);
        }
    }
    const int tail = node.tailCount;
    if (Signed(total) <= tail) return 0;
    return Signed(total - Bits(tail));
}

int TimeStretchBlockProcessor::FillIncoming(volatile unsigned* arguments) {
    auto* const state = Pointer<TimeStretchStreamState>(arguments[0]);
    auto& node = *static_cast<volatile TimeStretchStreamState*>(state);
    volatile unsigned wantedAddress = Address(arguments + 1);
    auto* const outputCell = Pointer<unsigned char*>(Address(arguments + 3));
    const int first = TakeOverlap(state, outputCell, wantedAddress);
    const int remainingAfterFirst = Signed(arguments[1]);
    arguments[0] = Bits(first);
    if (remainingAfterFirst == 0) return first;
    if (remainingAfterFirst < 0) return Signed(arguments[0]);
    int shift = 0;
    do {
        const int onHand = node.inputAvailable;
        const int block = node.blockSize;
        if (onHand < block) break;
        if (onHand < Signed(Bits(block) * 2u)) {
            shift = 0;
        } else {
            const unsigned scale = Cell(Address(state) + 0x24u);
            volatile unsigned quantizerWords[2] = {Bits(block), scale};
            shift = QuantizeShift(Pointer<float>(Address(state) + 0x28u),
                Pointer<unsigned char*>(Address(state) + 0x1cu), quantizerWords);
        }
        volatile unsigned sourceAddress = Address(arguments + 2);
        Splice(state, shift, sourceAddress);
        wantedAddress = Address(arguments + 1);
        const int taken = TakeOverlap(state, outputCell, wantedAddress);
        arguments[0] = arguments[0] + Bits(taken);
    } while (Signed(arguments[1]) > 0);

    unsigned from;
    if (shift > 0) {
        const unsigned blockForCopy = Bits(node.blockSize);
        const unsigned heldSource = arguments[2];
        CopyBlock_819670(Pointer<void>(Address(state) + 0x40u),
                        Pointer<const void>(heldSource), blockForCopy << 2);
        const unsigned blockAfter = Bits(node.blockSize);
        node.tailCount = Signed(blockAfter);
        from = heldSource + (blockAfter << 2);
    } else {
        from = arguments[2];
    }
    if (Signed(arguments[1]) > 0) {
        int count = node.inputAvailable;
        if (Signed(arguments[1]) <= count) count = Signed(arguments[1]);
        const unsigned destination = arguments[3];
        CopyBlock_819670(Pointer<void>(destination), Pointer<const void>(from), Bits(count) << 2);
        node.inputAvailable = Signed(Bits(node.inputAvailable) - Bits(count));
        arguments[0] = arguments[0] + Bits(count);
    }
    return Signed(arguments[0]);
}

} // namespace nfs::audio
