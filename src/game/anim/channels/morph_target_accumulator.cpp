#include "game/anim/channels/delta_accumulators.h"

namespace nfs::anim {
namespace {

// Actual F=S-1C. Original span is held in EBX; its S+4 cell becomes
// GroupIndex. Original applied S+8 becomes TargetFrame, and seed S+10
// becomes PackedSamples. These are aliases, not copies in a private frame.
struct TargetFrame {
    volatile unsigned* words;
    volatile unsigned& CopiedValues() const { return words[0x10 / 4]; }
    volatile unsigned& DescriptorBackup() const { return words[0x14 / 4]; }
    volatile unsigned& Sample() const { return words[0x18 / 4]; }
    volatile unsigned& GroupIndex() const { return words[0x20 / 4]; }
    volatile unsigned& Target() const { return words[0x24 / 4]; }
    volatile unsigned& Wanted() const { return words[0x28 / 4]; }
    volatile unsigned& SeedWords() const { return words[0x2c / 4]; }
    volatile unsigned& PackedSamples() const { return words[0x2c / 4]; }
    volatile unsigned& OutputWords() const { return words[0x30 / 4]; }
    volatile unsigned& GroupCount() const { return words[0x34 / 4]; }
    volatile unsigned& GroupIds() const { return words[0x38 / 4]; }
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

// Native wide FILD/FMUL/FADD/FADD/FSTP32, with the eight-bit tail's
// distinct association. No intermediate float spill or numeric rewrite.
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
}  // namespace

class MorphTargetAccumulator::Walk {
public:
    Walk(TargetFrame frame, unsigned descriptor, int applied, int wanted,
         int span)
        : frame_(frame), descriptor_(descriptor), applied_(applied),
          wanted_(wanted), span_(static_cast<unsigned>(span)),
          eax_(static_cast<unsigned>(applied)) {}

    unsigned Run() {
        if (wanted_ > applied_ && wanted_ != 0 && applied_ != -1)
            SeedForward();
        else
            SeedNeutral();
        wanted_ = Signed(frame_.Wanted());
        if (wanted_ == 0) return eax_;

        const unsigned packed = descriptor_ + Half(descriptor_) * 12u + 4u;
        frame_.PackedSamples() = packed;
        const unsigned kind = Byte(descriptor_ + 2u);
        eax_ = (packed & 0xffffff00u) | kind;
        if (kind != 8 && kind != 16) return eax_;

        // Both accepted widths overwrite EAX with the late target word,
        // including the no-row path, then write that same word back.
        eax_ = frame_.Target();
        frame_.Target() = eax_;
        if (Signed(eax_) >= wanted_) return eax_;
        AccumulateTargets(kind == 16 ? 2u : 1u);
        return eax_;
    }

private:
    void SeedForward() {
        unsigned seed = frame_.SeedWords();
        output_ = frame_.OutputWords();
        if (output_ == seed) return;
        unsigned count = frame_.GroupCount();
        eax_ = 0;
        frame_.GroupIndex() = 0;
        if (Signed(count) <= 0) return;
        do {
            unsigned base = Half(frame_.GroupIds() + eax_ * 2u) * span_;
            unsigned copied = 0;
            if (Signed(span_) >= 4) {
                unsigned out = output_ + base * 4u;
                unsigned source = seed + base * 4u;
                unsigned blocks = (span_ - 4u) / 4u + 1u;
                copied = blocks * 4u;
                base += copied;
                frame_.CopiedValues() = copied;
                do {
                    for (unsigned k = 0; k != 4; ++k)
                        Store(out + k * 4u, Word(source + k * 4u));
                    out += 16u;
                    source += 16u;
                } while (--blocks != 0);
                copied = frame_.CopiedValues();
                seed = frame_.SeedWords();
                descriptor_ = frame_.DescriptorBackup();
                output_ = frame_.OutputWords();
            }
            if (Signed(copied) < Signed(span_)) {
                unsigned out = output_ + base * 4u;
                const unsigned delta = seed - output_;
                unsigned left = span_ - copied;
                do {
                    Store(out, Word(out + delta));
                    out += 4u;
                } while (--left != 0);
                output_ = frame_.OutputWords();
            }
            eax_ = frame_.GroupIndex();
            count = frame_.GroupCount();
            ++eax_;
            frame_.GroupIndex() = eax_;
        } while (Signed(eax_) < Signed(count));
    }

    void SeedNeutral() {
        eax_ = frame_.GroupCount();
        unsigned index = 0;
        frame_.GroupIndex() = 0;
        if (Signed(eax_) > 0) {
            do {
                unsigned base = Half(frame_.GroupIds() + index * 2u) * span_;
                unsigned copied = 0;
                eax_ = descriptor_ + base * 12u + 4u;
                if (Signed(span_) >= 4) {
                    unsigned out = frame_.OutputWords() + base * 4u;
                    unsigned blocks = (span_ - 4u) / 4u + 1u;
                    copied = blocks * 4u;
                    base += copied;
                    frame_.CopiedValues() = copied;
                    do {
                        for (unsigned k = 0; k != 4; ++k)
                            Store(out + k * 4u, Word(eax_ + k * 12u + 8u));
                        out += 16u;
                        eax_ += 48u;
                    } while (--blocks != 0);
                    copied = frame_.CopiedValues();
                    index = frame_.GroupIndex();
                }
                if (Signed(copied) < Signed(span_)) {
                    unsigned source = eax_ + 8u;
                    eax_ = frame_.OutputWords();
                    unsigned out = eax_ + base * 4u;
                    eax_ = span_ - copied;
                    do {
                        Store(out, Word(source));
                        out += 4u;
                        source += 12u;
                        --eax_;
                    } while (eax_ != 0);
                }
                eax_ = frame_.GroupCount();
                ++index;
                frame_.GroupIndex() = index;
            } while (Signed(index) < Signed(eax_));
        }
        output_ = frame_.OutputWords();
        frame_.Target() = 0;
    }

    void AccumulateTargets(unsigned stride) {
        do {
            const unsigned count = frame_.GroupCount();
            if (stride == 2) eax_ = count;
            else eax_ = 0;
            frame_.GroupIndex() = 0;
            if (Signed(count) > 0) {
                do {
                    AccumulateGroup(stride);
                    eax_ = frame_.GroupIndex();
                    const unsigned groups = frame_.GroupCount();
                    ++eax_;
                    frame_.GroupIndex() = eax_;
                    if (Signed(eax_) >= Signed(groups)) break;
                } while (true);
            }
            eax_ = frame_.Target();
            const unsigned wanted = frame_.Wanted();
            ++eax_;
            frame_.Target() = eax_;
            if (Signed(eax_) >= Signed(wanted)) break;
        } while (true);
    }

    void AccumulateGroup(unsigned stride) {
        const unsigned ids = frame_.GroupIds();
        // Eight-bit group index is the held EAX from its preceding update;
        // sixteen-bit obtains it from the actual reused span cell.
        const unsigned index = stride == 2 ? frame_.GroupIndex() : eax_;
        const unsigned id = Half(ids + index * 2u);
        unsigned base;
        unsigned source;
        if (stride == 2) {
            const unsigned count = Half(descriptor_);
            base = id * span_;
            const unsigned targetIndex = count * frame_.Target();
            source = frame_.PackedSamples() + (targetIndex + base) * 2u;
        } else {
            const unsigned count = Half(descriptor_);
            base = id * span_;
            const unsigned targetIndex = count * frame_.Target();
            const unsigned packed = frame_.PackedSamples();
            source = targetIndex + packed + base;
        }
        eax_ = descriptor_ + base * 12u + 4u;
        unsigned copied = 0;
        if (Signed(span_) >= 4) {
            unsigned blocks = (span_ - 4u) / 4u + 1u;
            copied = blocks * 4u;
            unsigned out = (stride == 2 ? output_ : frame_.OutputWords()) + base * 4u;
            frame_.CopiedValues() = copied;
            do {
                frame_.Sample() = Sample(source, stride);
                const unsigned blockTerm = eax_;
                eax_ += 48u;
                source += stride * 4u;
                Add(&frame_.Sample(), blockTerm, out, true);
                for (unsigned k = 1; k != 4; ++k) {
                    frame_.Sample() = Sample(source - stride * (4u - k), stride);
                    Add(&frame_.Sample(), blockTerm + k * 12u,
                        out + k * 4u, true);
                }
                out += 16u;
            } while (--blocks != 0);
            descriptor_ = frame_.DescriptorBackup();
            copied = frame_.CopiedValues();
            if (stride == 2) output_ = frame_.OutputWords();
        }
        if (Signed(copied) < Signed(span_)) {
            unsigned out = (stride == 2 ? output_ : frame_.OutputWords()) +
                (base + copied) * 4u;
            unsigned left = span_ - copied;
            do {
                frame_.Sample() = Sample(source, stride);
                eax_ += 12u;
                source += stride;
                Add(&frame_.Sample(), eax_ - 12u, out, stride == 2);
                out += 4u;
            } while (--left != 0);
            if (stride == 2) output_ = frame_.OutputWords();
        }
    }

    TargetFrame frame_;
    unsigned descriptor_;
    int applied_;
    int wanted_;
    unsigned span_;
    unsigned eax_;
    unsigned output_;
};

unsigned MorphTargetAccumulator::Run(volatile unsigned* frame,
                                     unsigned descriptor, int applied,
                                     int wanted, int span) {
    return Walk({frame}, descriptor, applied, wanted, span).Run();
}
}  // namespace nfs::anim
