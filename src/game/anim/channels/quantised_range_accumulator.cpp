#include "game/anim/channels/delta_accumulators.h"

namespace nfs::anim {
namespace {

// Actual F=S-18, not a file/object layout. Each accessor forms a reference
// without loading. Contextual aliases deliberately expose native cell reuse.
struct RangeFrame {
    volatile unsigned* words;
    volatile unsigned& TableBackup() const { return words[0x10 / 4]; }
    volatile unsigned& DescriptorBackup() const { return words[0x14 / 4]; }
    volatile unsigned& FirstTerm() const { return words[0x1c / 4]; }
    volatile unsigned& BlockSample() const { return words[0x1c / 4]; }
    volatile unsigned& TrailingNibble() const { return words[0x1c / 4]; }
    volatile unsigned& AppliedFrame() const { return words[0x24 / 4]; }
    volatile unsigned& WholeRowsRemaining() const { return words[0x24 / 4]; }
    volatile unsigned& NibbleSample() const { return words[0x24 / 4]; }
    volatile unsigned& WantedFrame() const { return words[0x28 / 4]; }
    volatile unsigned& BlocksRemaining() const { return words[0x28 / 4]; }
    volatile unsigned& TailSample() const { return words[0x28 / 4]; }
    volatile unsigned& NibbleRowsRemaining() const { return words[0x28 / 4]; }
    volatile unsigned& SeedWords() const { return words[0x2c / 4]; }
    volatile unsigned& OutputWords() const { return words[0x30 / 4]; }
};
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
unsigned Sample(unsigned address, unsigned stride) {
    return stride == 2 ? Half(address) : Byte(address);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }

// Sole rounding is the native FSTP32. Both addition associations occur.
void Add(volatile unsigned* sample, unsigned term, unsigned address,
         bool floorFirst) {
    auto& output = *reinterpret_cast<volatile float*>(address);
    const auto& scale = *reinterpret_cast<const volatile float*>(term + 4u);
    const auto& floor = *reinterpret_cast<const volatile float*>(term);
    if (floorFirst) {
        asm volatile("fildl %1; fmuls %2; fadds %3; fadds %0; fstps %0"
                     : "+m"(output) : "m"(*sample), "m"(scale), "m"(floor)
                     : "st", "memory");
    } else {
        asm volatile("fildl %1; fmuls %2; fadds %0; fadds %3; fstps %0"
                     : "+m"(output) : "m"(*sample), "m"(scale), "m"(floor)
                     : "st", "memory");
    }
}

// Native 490096/49018E loads the sample before writing the decremented
// actual block counter. Either cell may overlap the contribution operands.
void AddLastInBlock(volatile unsigned* sample, unsigned term, unsigned address,
                    volatile unsigned* counter, unsigned next) {
    auto& output = *reinterpret_cast<volatile float*>(address);
    const auto& scale = *reinterpret_cast<const volatile float*>(term + 4u);
    const auto& floor = *reinterpret_cast<const volatile float*>(term);
    asm volatile("fildl %2; movl %5,%1; fmuls %3; fadds %4; fadds %0; fstps %0"
                 : "+m"(output), "=m"(*counter)
                 : "m"(*sample), "m"(scale), "m"(floor), "r"(next)
                 : "st", "memory");
}

// One byte is captured before either contribution. The high scratch store
// follows low FMUL but precedes low output/offset reads and its FSTP32;
// the high FILD then rereads that actual scratch after the low output store.
void AddNibblePair(volatile unsigned* sample, unsigned high,
                   unsigned term, unsigned address) {
    auto& lowOutput = *reinterpret_cast<volatile float*>(address);
    auto& highOutput = *reinterpret_cast<volatile float*>(address + 4u);
    const auto& lowScale = *reinterpret_cast<const volatile float*>(term + 4u);
    const auto& lowFloor = *reinterpret_cast<const volatile float*>(term);
    const auto& highScale = *reinterpret_cast<const volatile float*>(term + 16u);
    const auto& highFloor = *reinterpret_cast<const volatile float*>(term + 12u);
    asm volatile("fildl %2; fmuls %4; movl %3,%2; fadds %0; fadds %5; fstps %0; "
                 "fildl %2; fmuls %6; fadds %1; fadds %7; fstps %1"
                 : "+m"(lowOutput), "+m"(highOutput), "+m"(*sample)
                 : "r"(high), "m"(lowScale), "m"(lowFloor),
                   "m"(highScale), "m"(highFloor)
                 : "st", "memory");
}
}  // namespace

class QuantisedRangeAccumulator::Walk {
public:
    Walk(RangeFrame frame, unsigned descriptor, int applied, int wanted,
         int width, unsigned table)
        : frame_(frame), descriptor_(descriptor), applied_(applied),
          wanted_(wanted), width_(static_cast<unsigned>(width)), table_(table) {}

    unsigned Run() {
        output_ = frame_.OutputWords();
        if (wanted_ > applied_ && wanted_ != 0 && applied_ != -1) {
            const unsigned seed = frame_.SeedWords();
            if (seed != output_) {
                auto* destination = reinterpret_cast<unsigned*>(output_);
                auto* source = reinterpret_cast<const unsigned*>(seed);
                unsigned count = width_;
                asm volatile("rep movsl"
                             : "+D"(destination), "+S"(source), "+c"(count)
                             : : "memory", "cc");
                wanted_ = Signed(frame_.WantedFrame());
            }
        } else {
            SeedNeutral();
        }
        if (wanted_ == 0) return output_;

        const unsigned terms = Half(descriptor_);
        const unsigned packed = descriptor_ + terms * 12u + 4u;
        const unsigned kind = Byte(descriptor_ + 2u);
        if (kind == 16 || kind == 8) {
            const unsigned first = frame_.FirstTerm();
            const unsigned stride = kind == 16 ? 2u : 1u;
            const unsigned source = packed +
                (terms * static_cast<unsigned>(applied_) + first) * stride;
            const unsigned wanted = frame_.WantedFrame();
            const unsigned applied = frame_.AppliedFrame();
            if (Signed(applied) >= Signed(wanted)) return output_;
            frame_.WholeRowsRemaining() = wanted - applied;
            WholeSamples(source, stride);
        } else if (kind == 4) {
            // The whole first-term word is the byte offset; only its low
            // bit chooses the starting half. This is not a nibble index.
            const unsigned firstLow = Byte(
                reinterpret_cast<unsigned>(&frame_.FirstTerm()));
            unsigned source = packed + ((terms + 1u) >> 1) *
                static_cast<unsigned>(applied_);
            source += frame_.FirstTerm();
            const unsigned wanted = frame_.WantedFrame();
            const bool highFirst = (firstLow & 1u) != 0;
            if (applied_ >= Signed(wanted)) return output_;
            const unsigned limit = width_ - 1u;
            frame_.TrailingNibble() = (highFirst ? limit : width_) & 1u;
            frame_.NibbleRowsRemaining() = wanted - static_cast<unsigned>(applied_);
            Nibbles(source, limit, highFirst);
        }
        return output_;
    }

private:
    void SeedNeutral() {
        unsigned copied = 0;
        if (Signed(width_) >= 4) {
            unsigned blocks = (width_ - 4u) / 4u + 1u;
            unsigned out = output_;
            copied = blocks * 4u;
            do {
                for (unsigned k = 0; k != 4; ++k)
                    Store(out + k * 4u, Word(table_ + k * 12u + 8u));
                table_ += 48u;
                out += 16u;
            } while (--blocks != 0);
            descriptor_ = frame_.DescriptorBackup();
            wanted_ = Signed(frame_.WantedFrame());
        }
        if (Signed(copied) < Signed(width_)) {
            table_ += 8u;
            do {
                const unsigned value = Word(table_);
                table_ += 12u;
                Store(output_ + copied * 4u, value);
                ++copied;
            } while (Signed(copied) < Signed(width_));
        }
        frame_.AppliedFrame() = 0;
        applied_ = Signed(frame_.AppliedFrame());
    }

    void WholeSamples(unsigned source, unsigned stride) {
        do {
            unsigned term = frame_.TableBackup();
            unsigned copied = 0;
            if (Signed(width_) >= 4) {
                unsigned blocks = (width_ - 4u) / 4u + 1u;
                frame_.BlocksRemaining() = blocks;
                copied = blocks * 4u;
                unsigned out = output_;
                do {
                    frame_.BlockSample() = Sample(source, stride);
                    const unsigned blockTerm = term;
                    source += stride * 4u;
                    term += 48u;
                    Add(&frame_.BlockSample(), blockTerm, out, false);
                    for (unsigned k = 1; k != 3; ++k) {
                        frame_.BlockSample() = Sample(source - stride * (4u - k), stride);
                        Add(&frame_.BlockSample(), blockTerm + k * 12u,
                            out + k * 4u, true);
                    }
                    frame_.BlockSample() = Sample(source - stride, stride);
                    blocks = frame_.BlocksRemaining() - 1u;
                    AddLastInBlock(&frame_.BlockSample(), blockTerm + 36u,
                                   out + 12u, &frame_.BlocksRemaining(), blocks);
                    out += 16u;
                } while (blocks != 0);
            }
            if (Signed(copied) < Signed(width_)) {
                do {
                    frame_.TailSample() = Sample(source, stride);
                    source += stride;
                    term += 12u;
                    Add(&frame_.TailSample(), term - 12u,
                        output_ + copied * 4u, false);
                    ++copied;
                } while (Signed(copied) < Signed(width_));
            }
            const unsigned remaining = frame_.WholeRowsRemaining() - 1u;
            frame_.WholeRowsRemaining() = remaining;
            if (remaining == 0) break;
        } while (true);
    }

    void Nibbles(unsigned source, unsigned limit, bool highFirst) {
        do {
            unsigned term = frame_.TableBackup();
            unsigned index = 0;
            if (Signed(limit) > 0) {
                if (highFirst) {
                    frame_.NibbleSample() = Byte(source) >> 4;
                    index = 1;
                    ++source;
                    term += 12u;
                    Add(&frame_.NibbleSample(), term - 12u, output_, false);
                }
                while (Signed(index) < Signed(limit)) {
                    const unsigned byte = Byte(source);
                    frame_.NibbleSample() = byte & 15u;
                    AddNibblePair(&frame_.NibbleSample(), byte >> 4,
                                  term, output_ + index * 4u);
                    ++source;
                    index += 2u;
                    term += 24u;
                }
            }
            if (frame_.TrailingNibble() != 0) {
                const unsigned byte = Byte(source);
                ++source;
                frame_.NibbleSample() = byte & 15u;
                Add(&frame_.NibbleSample(), term, output_ + index * 4u, false);
            }
            const unsigned remaining = frame_.NibbleRowsRemaining() - 1u;
            frame_.NibbleRowsRemaining() = remaining;
            if (remaining == 0) break;
        } while (true);
    }

    RangeFrame frame_;
    unsigned descriptor_;
    int applied_;
    int wanted_;
    unsigned width_;
    unsigned table_;
    unsigned output_;
};

unsigned QuantisedRangeAccumulator::Run(volatile unsigned* frame,
                                        unsigned descriptor, int applied,
                                        int wanted, int width, unsigned table) {
    return Walk({frame}, descriptor, applied, wanted, width, table).Run();
}
}  // namespace nfs::anim
