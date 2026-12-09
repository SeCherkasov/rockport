#include "game/anim/channels/weighted_morph_accumulator.h"

namespace nfs::anim {
namespace {

// The actual S-1C frame, not a descriptor/file layout. Forming a reference
// does not load it. Contextual names below deliberately alias reused cells.
struct MorphFrame {
    volatile unsigned* words;
    volatile unsigned& DescriptorBackup() const { return words[0x10 / 4]; }
    volatile unsigned& PackedSamples() const { return words[0x14 / 4]; }
    volatile unsigned& BlockSample() const { return words[0x18 / 4]; }
    // Original applied S+4 becomes the group index on the reset/walk paths.
    volatile unsigned& AppliedFrame() const { return words[0x20 / 4]; }
    volatile unsigned& GroupIndex() const { return words[0x20 / 4]; }
    volatile unsigned& WantedFrame() const { return words[0x24 / 4]; }
    // Original seed S+C becomes the current accumulation target.
    volatile unsigned& SeedWords() const { return words[0x28 / 4]; }
    volatile unsigned& TargetFrame() const { return words[0x28 / 4]; }
    volatile unsigned& OutputBase() const { return words[0x2c / 4]; }
    // Original span S+14 is held in EDI by the raw entry. The same cell is
    // reused for the seed countdown, block length and tail sample scratch.
    volatile unsigned& ForwardGroupsRemaining() const { return words[0x30 / 4]; }
    volatile unsigned& CopiedValues() const { return words[0x30 / 4]; }
    volatile unsigned& TailSample() const { return words[0x30 / 4]; }
    volatile unsigned& OutputOffsets() const { return words[0x34 / 4]; }
    volatile unsigned& Weight() const { return words[0x38 / 4]; }
    volatile unsigned& GroupCount() const { return words[0x3c / 4]; }
    volatile unsigned& GroupIds() const { return words[0x40 / 4]; }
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

// Keep the contribution wide until its sole FSTP32. In particular the weight
// operand is the actual original S+1C cell, reread after scale/offset and
// before the output load on EVERY contribution, including unrolled blocks.
void Add(volatile unsigned* sample, unsigned term, unsigned outputAddress,
         const volatile unsigned* weight) {
    auto& output = *reinterpret_cast<volatile float*>(outputAddress);
    const auto& scale = *reinterpret_cast<const volatile float*>(term + 4u);
    const auto& floor = *reinterpret_cast<const volatile float*>(term);
    const auto& factor = *reinterpret_cast<const volatile float*>(weight);
    asm volatile("fildl %1; fmuls %2; fadds %3; fmuls %4; fadds %0; fstps %0"
                 : "+m"(output)
                 : "m"(*sample), "m"(scale), "m"(floor), "m"(factor)
                 : "st", "memory");
}

}  // namespace

class WeightedMorphAccumulator::Walk {
public:
    Walk(MorphFrame frame, unsigned descriptor, int applied, int wanted,
         int span)
        : frame_(frame), descriptor_(descriptor), applied_(applied),
          wanted_(wanted), span_(static_cast<unsigned>(span)),
          eax_(static_cast<unsigned>(wanted)) {}

    unsigned Run() {
        if (wanted_ != 0 && applied_ != -1 && wanted_ > applied_) {
            SeedForward();
        } else {
            SeedNeutral();
        }
        wanted_ = Signed(frame_.WantedFrame());
        if (wanted_ == 0) return eax_;

        const unsigned packed = descriptor_ + Half(descriptor_) * 12u + 4u;
        frame_.PackedSamples() = packed;
        const unsigned kind = Byte(descriptor_ + 2u);
        eax_ = (packed & 0xffffff00u) | kind;
        if (kind != 8 && kind != 16) return eax_;

        frame_.TargetFrame() = static_cast<unsigned>(applied_);
        if (applied_ >= wanted_) return eax_;
        AccumulateTargets(kind == 16 ? 2u : 1u);
        return eax_;
    }

private:
    void SeedForward() {
        eax_ = frame_.GroupCount();
        if (Signed(eax_) <= 0) return;
        unsigned ids = frame_.GroupIds();
        const unsigned seed = frame_.SeedWords();
        frame_.ForwardGroupsRemaining() = eax_;
        do {
            const unsigned id = Half(ids);
            const unsigned offset = Half(frame_.OutputOffsets() + id * 2u);
            unsigned tailOffset = offset;
            eax_ = 0;
            if (Signed(span_) >= 4) {
                unsigned out = frame_.OutputBase() + offset * 4u;
                tailOffset += ((span_ - 4u) / 4u + 1u) * 4u;
                do {
                    // The native seed rereads this ID after every store;
                    // an output alias may change the following source index.
                    for (unsigned k = 0; k != 4; ++k) {
                        const unsigned source = Half(ids) * span_ + eax_ + k;
                        Store(out + k * 4u, Word(seed + source * 4u));
                    }
                    eax_ += 4u;
                    out += 16u;
                } while (Signed(eax_) < Signed(span_ - 3u));
                descriptor_ = frame_.DescriptorBackup();
                applied_ = Signed(frame_.AppliedFrame());
            }
            if (Signed(eax_) < Signed(span_)) {
                unsigned out = frame_.OutputBase() + tailOffset * 4u;
                do {
                    const unsigned source = Half(ids) * span_ + eax_;
                    Store(out, Word(seed + source * 4u));
                    out += 4u;
                    ++eax_;
                } while (Signed(eax_) < Signed(span_));
                applied_ = Signed(frame_.AppliedFrame());
            }
            eax_ = frame_.ForwardGroupsRemaining();
            ids += 2u;
            --eax_;
            frame_.ForwardGroupsRemaining() = eax_;
        } while (eax_ != 0);
    }

    void SeedNeutral() {
        unsigned count = frame_.GroupCount();
        eax_ = 0;
        frame_.GroupIndex() = 0;
        if (Signed(count) > 0) {
            do {
                const unsigned ids = frame_.GroupIds();
                const unsigned id = Half(ids + eax_ * 2u);
                const unsigned offset = Half(frame_.OutputOffsets() + id * 2u);
                eax_ = descriptor_ + id * span_ * 12u + 4u;
                unsigned copied = 0;
                unsigned tailOffset = offset;
                if (Signed(span_) >= 4) {
                    unsigned out = frame_.OutputBase() + offset * 4u;
                    unsigned blocks = (span_ - 4u) / 4u + 1u;
                    copied = blocks * 4u;
                    tailOffset += copied;
                    frame_.CopiedValues() = copied;
                    do {
                        for (unsigned k = 0; k != 4; ++k) {
                            Store(out + k * 4u, Word(eax_ + k * 12u + 8u));
                        }
                        out += 16u;
                        eax_ += 48u;
                    } while (--blocks != 0);
                    copied = frame_.CopiedValues();
                }
                if (Signed(copied) < Signed(span_)) {
                    unsigned out = frame_.OutputBase() + tailOffset * 4u;
                    unsigned left = span_ - copied;
                    eax_ += 8u;
                    do {
                        Store(out, Word(eax_));
                        out += 4u;
                        eax_ += 12u;
                    } while (--left != 0);
                }
                eax_ = frame_.GroupIndex();
                count = frame_.GroupCount();
                ++eax_;
                frame_.GroupIndex() = eax_;
            } while (Signed(eax_) < Signed(count));
        }
        applied_ = 0;
    }

    void AccumulateTargets(unsigned stride) {
        do {
            eax_ = frame_.GroupCount();
            frame_.GroupIndex() = 0;
            if (Signed(eax_) > 0) {
                do {
                    AccumulateGroup(stride);
                    eax_ = frame_.GroupIndex();
                    const unsigned count = frame_.GroupCount();
                    ++eax_;
                    frame_.GroupIndex() = eax_;
                    if (Signed(eax_) >= Signed(count)) break;
                } while (true);
            }
            eax_ = frame_.TargetFrame();
            const unsigned wanted = frame_.WantedFrame();
            ++eax_;
            frame_.TargetFrame() = eax_;
            if (Signed(eax_) >= Signed(wanted)) break;
        } while (true);
    }

    void AccumulateGroup(unsigned stride) {
        const unsigned ids = frame_.GroupIds();
        const unsigned index = frame_.GroupIndex();
        const unsigned id = Half(ids + index * 2u);
        unsigned source;
        unsigned term;
        // The two widths read the packed base/count in a different order.
        if (stride == 2) {
            const unsigned count = Half(descriptor_);
            unsigned sampleIndex = count * frame_.TargetFrame();
            const unsigned base = id * span_;
            sampleIndex += base;
            const unsigned packed = frame_.PackedSamples();
            source = packed + sampleIndex * 2u;
            term = descriptor_ + base * 12u + 4u;
        } else {
            const unsigned packed = frame_.PackedSamples();
            const unsigned base = span_ * id;
            term = descriptor_ + base * 12u + 4u;
            const unsigned count = Half(descriptor_);
            source = count * frame_.TargetFrame() + packed + base;
        }
        const unsigned offset = Half(frame_.OutputOffsets() + id * 2u);
        frame_.CopiedValues() = 0;
        unsigned tailOffset = offset;
        if (Signed(span_) >= 4) {
            unsigned out = frame_.OutputBase() + offset * 4u;
            unsigned blocks = (span_ - 4u) / 4u + 1u;
            const unsigned copied = blocks * 4u;
            tailOffset += copied;
            frame_.CopiedValues() = copied;
            do {
                frame_.BlockSample() = Sample(source, stride);
                const unsigned blockTerm = term;
                term += 48u;
                source += stride * 4u;
                Add(&frame_.BlockSample(), blockTerm, out, &frame_.Weight());
                for (unsigned k = 1; k != 4; ++k) {
                    frame_.BlockSample() = Sample(source - stride * (4u - k), stride);
                    Add(&frame_.BlockSample(), blockTerm + k * 12u,
                        out + k * 4u, &frame_.Weight());
                }
                out += 16u;
            } while (--blocks != 0);
            descriptor_ = frame_.DescriptorBackup();
        }
        if (Signed(frame_.CopiedValues()) < Signed(span_)) {
            unsigned out = frame_.OutputBase() + tailOffset * 4u;
            const unsigned copied = frame_.CopiedValues();
            unsigned left = span_ - copied;
            do {
                frame_.TailSample() = Sample(source, stride);
                term += 12u;
                source += stride;
                Add(&frame_.TailSample(), term - 12u, out, &frame_.Weight());
                out += 4u;
            } while (--left != 0);
        }
    }

    MorphFrame frame_;
    unsigned descriptor_;
    int applied_;
    int wanted_;
    unsigned span_;
    unsigned eax_;
};

unsigned WeightedMorphAccumulator::Run(volatile unsigned* frame,
                                       unsigned descriptor, int applied,
                                       int wanted, int span) {
    return Walk({frame}, descriptor, applied, wanted, span).Run();
}
}  // namespace nfs::anim
