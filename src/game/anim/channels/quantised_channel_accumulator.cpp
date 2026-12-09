#include "game/anim/channels/quantised_channel_accumulator.h"

namespace nfs::anim {
namespace {

// A view of the actual S-1C frame supplied by the raw entry, not a new
// descriptor layout. Accessors return volatile references: forming a view
// does not read the cell, and every use below retains its own late read/write.
struct AccumulationFrame {
    volatile unsigned* words;

    volatile unsigned& ChannelCount() const { return words[0x10 / 4]; }
    volatile unsigned& TermTable() const { return words[0x14 / 4]; }
    volatile unsigned& Descriptor() const { return words[0x18 / 4]; }

    // Original first-term S+4 aliases the unrolled nibble sample scratch.
    volatile unsigned& FirstTerm() const { return words[0x20 / 4]; }
    volatile unsigned& BlockNibbleSample() const { return words[0x20 / 4]; }

    // Original total S+8 is replaced by the channel index after raw IDIV.
    volatile unsigned& ChannelIndex() const { return words[0x24 / 4]; }

    // Original applied S+C: seed reload, then whole-sample scratch OR the
    // nibble row countdown. These contextual views alias the same cell.
    volatile unsigned& AppliedFrame() const { return words[0x28 / 4]; }
    volatile unsigned& WholeSample() const { return words[0x28 / 4]; }
    volatile unsigned& NibbleRowsRemaining() const { return words[0x28 / 4]; }

    // Original wanted S+10: late seed reload, then whole-row countdown OR
    // nibble output offset/tail-sample scratch. All four views alias.
    volatile unsigned& WantedFrame() const { return words[0x2c / 4]; }
    volatile unsigned& WholeRowsRemaining() const { return words[0x2c / 4]; }
    volatile unsigned& NibbleOutputOffset() const { return words[0x2c / 4]; }
    volatile unsigned& TailNibbleSample() const { return words[0x2c / 4]; }

    volatile unsigned& SeedWords() const { return words[0x30 / 4]; }
    volatile unsigned& OutputBase() const { return words[0x34 / 4]; }
    volatile unsigned& ValuesPerChannel() const { return words[0x38 / 4]; }
    volatile unsigned& ChannelOffsets() const { return words[0x3c / 4]; }
    volatile unsigned& Weight() const { return words[0x40 / 4]; }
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
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }

// One native contribution has no intermediate rounding: the sole store is
// FSTP32. Both the sample scratch and weight are actual incoming frame cells.
void Add(volatile unsigned* sample, unsigned term, unsigned destination,
         const volatile unsigned* weight) {
    auto& output = *reinterpret_cast<volatile float*>(destination);
    const auto& scale = *reinterpret_cast<const volatile float*>(term + 4);
    const auto& offset = *reinterpret_cast<const volatile float*>(term);
    const auto& factor = *reinterpret_cast<const volatile float*>(weight);
    asm volatile("fildl %1; fmuls %2; fadds %3; fmuls %4; fadds %0; fstps %0"
                 : "+m"(output)
                 : "m"(*sample), "m"(scale), "m"(offset), "m"(factor)
                 : "st", "memory");
}

// Only AL is changed by SETE/MOV AL in the nibble walk.
unsigned LowByte(unsigned eax, unsigned low) {
    return (eax & 0xffffff00u) | low;
}

}  // namespace

class QuantisedChannelAccumulator::Walk {
public:
    Walk(AccumulationFrame frame, unsigned table,
                        int from, int upto, unsigned channels)
        : frame_(frame), table_(table), from_(from), upto_(upto),
          self_(frame.Descriptor()), channels_(channels), eax_(channels) {}

    unsigned Run() {
        Seed();
        if (upto_ == 0) return eax_;
        const unsigned terms = Half(self_);
        const unsigned packed = self_ + terms * 12u + 4u;
        const unsigned kind = Byte(self_ + 2u);
        eax_ = LowByte(terms * 3u, kind);
        if (kind == 4) {
            const unsigned source = packed + ((terms + 1u) >> 1) *
                                               static_cast<unsigned>(from_);
            const unsigned first = frame_.FirstTerm() & 0xfffffffeu;
            eax_ = LowByte(0u - first, first == 0 ? 1u : 0u);
            if (from_ >= upto_) return eax_;
            frame_.NibbleRowsRemaining() = static_cast<unsigned>(upto_) -
                                     static_cast<unsigned>(from_);
            Nibbles(source);
        } else if (kind == 8 || kind == 16) {
            const unsigned source = packed + terms *
                static_cast<unsigned>(from_) * (kind == 16 ? 2u : 1u);
            if (from_ >= upto_) return eax_;
            frame_.WholeRowsRemaining() = static_cast<unsigned>(upto_) -
                                     static_cast<unsigned>(from_);
            Whole(source, kind == 16 ? 2u : 1u);
        }
        return eax_;
    }

private:
    void Seed() {
        if (upto_ != 0 && from_ != -1 && upto_ > from_) {
            eax_ = 0;
            frame_.ChannelIndex() = 0;
            if (Signed(channels_) <= 0) return;
            const unsigned source = frame_.SeedWords();
            do {
                const unsigned channel = frame_.ChannelIndex();
                unsigned offset = Half(frame_.ChannelOffsets() + channel * 2u);
                unsigned copied = 0;
                if (Signed(frame_.ValuesPerChannel()) >= 4) {
                    unsigned blocks = (frame_.ValuesPerChannel() - 4u) / 4u + 1u;
                    unsigned out = frame_.OutputBase() + offset * 4u;
                    copied = blocks * 4u;
                    do {
                        for (unsigned k = 0; k != 4; ++k) {
                            const unsigned value = Word(source + eax_ * 4u);
                            ++eax_;
                            Store(out + k * 4u, value);
                        }
                        out += 16;
                    } while (--blocks != 0);
                    from_ = Signed(frame_.AppliedFrame());
                }
                unsigned width = frame_.ValuesPerChannel();
                if (Signed(copied) < Signed(width)) {
                    unsigned out = frame_.OutputBase() + (offset + copied) * 4u;
                    unsigned left = width - copied;
                    do {
                        const unsigned value = Word(source + eax_ * 4u);
                        Store(out, value);
                        ++eax_;
                        out += 4;
                    } while (--left != 0);
                }
                const unsigned next = frame_.ChannelIndex() + 1u;
                const unsigned count = frame_.ChannelCount();
                frame_.ChannelIndex() = next;
                if (Signed(next) >= Signed(count)) break;
            } while (true);
        } else {
            unsigned channel = 0;
            frame_.ChannelIndex() = 0;
            eax_ = table_;
            if (Signed(channels_) > 0) {
                do {
                    unsigned width = frame_.ValuesPerChannel();
                    const unsigned offset = Half(frame_.ChannelOffsets() + channel * 2u);
                    unsigned copied = 0;
                    if (Signed(width) >= 4) {
                        unsigned out = frame_.OutputBase() + offset * 4u;
                        width = frame_.ValuesPerChannel();
                        unsigned blocks = (width - 4u) / 4u + 1u;
                        copied = blocks * 4u;
                        do {
                            for (unsigned k = 0; k != 4; ++k) {
                                const unsigned value = Word(eax_ + 8u);
                                if (k != 3) eax_ += 12;
                                Store(out + k * 4u, value);
                                if (k == 3) eax_ += 12;
                            }
                            out += 16;
                        } while (--blocks != 0);
                        channel = frame_.ChannelIndex();
                    } else {
                        width = frame_.ValuesPerChannel();
                    }
                    if (Signed(copied) < Signed(width)) {
                        unsigned out = frame_.OutputBase() + (offset + copied) * 4u;
                        unsigned left = width - copied;
                        do {
                            const unsigned value = Word(eax_ + 8u);
                            Store(out, value);
                            eax_ += 12;
                            out += 4;
                        } while (--left != 0);
                    }
                    const unsigned count = frame_.ChannelCount();
                    ++channel;
                    frame_.ChannelIndex() = channel;
                    if (Signed(channel) >= Signed(count)) break;
                } while (true);
            }
            from_ = 0;
        }
        upto_ = Signed(frame_.WantedFrame());
        self_ = frame_.Descriptor();
    }

    void Whole(unsigned source, unsigned stride) {
        do {
            const unsigned count = frame_.ChannelCount();
            eax_ = frame_.TermTable();
            unsigned channel = 0;
            frame_.ChannelIndex() = 0;
            if (Signed(count) > 0) {
                do {
                    const unsigned offset = Half(frame_.ChannelOffsets() + channel * 2u);
                    unsigned width = frame_.ValuesPerChannel();
                    unsigned copied = 0;
                    if (Signed(width) >= 4) {
                        unsigned blocks = (frame_.ValuesPerChannel() - 4u) / 4u + 1u;
                        unsigned out = frame_.OutputBase() + offset * 4u;
                        copied = blocks * 4u;
                        do {
                            // Native advances the term register over the whole
                            // block before its first FSTP32; subsequent samples
                            // are still read after preceding output stores.
                            const unsigned first = stride == 2 ? Half(source) : Byte(source);
                            frame_.WholeSample() = first;
                            const unsigned term = eax_;
                            eax_ += 48;
                            source += stride * 4u;
                            Add(&frame_.WholeSample(), term, out,
                                &frame_.Weight());
                            for (unsigned k = 1; k != 4; ++k) {
                                const unsigned sample = source - stride * (4u - k);
                                frame_.WholeSample() = stride == 2 ? Half(sample) : Byte(sample);
                                Add(&frame_.WholeSample(), term + k * 12u,
                                    out + k * 4u, &frame_.Weight());
                            }
                            out += 16;
                        } while (--blocks != 0);
                        channel = frame_.ChannelIndex();
                    }
                    width = frame_.ValuesPerChannel();
                    if (Signed(copied) < Signed(width)) {
                        unsigned out = frame_.OutputBase() + (offset + copied) * 4u;
                        unsigned left = width - copied;
                        do {
                            frame_.WholeSample() = stride == 2 ? Half(source) : Byte(source);
                            eax_ += 12;
                            source += stride;
                            Add(&frame_.WholeSample(), eax_ - 12u, out,
                                &frame_.Weight());
                            out += 4;
                        } while (--left != 0);
                    }
                    const unsigned nextCount = frame_.ChannelCount();
                    ++channel;
                    frame_.ChannelIndex() = channel;
                    if (Signed(channel) >= Signed(nextCount)) break;
                } while (true);
            }
            const unsigned left = frame_.WholeRowsRemaining() - 1u;
            frame_.WholeRowsRemaining() = left;
            if (left == 0) break;
        } while (true);
    }

    void Nibbles(unsigned source) {
        do {
            const unsigned count = frame_.ChannelCount();
            unsigned term = frame_.TermTable();
            frame_.ChannelIndex() = 0;
            if (Signed(count) > 0) {
                do {
                    const unsigned channel = frame_.ChannelIndex();
                    const unsigned offset = Half(frame_.ChannelOffsets() + channel * 2u);
                    frame_.NibbleOutputOffset() = offset;
                    const unsigned width = frame_.ValuesPerChannel();
                    unsigned copied = 0;
                    if (Signed(width) >= 4) {
                        unsigned out = frame_.OutputBase() + frame_.NibbleOutputOffset() * 4u;
                        unsigned blocks = (frame_.ValuesPerChannel() - 4u) / 4u + 1u;
                        copied = blocks * 4u;
                        do {
                            for (unsigned k = 0; k != 4; ++k) {
                                const unsigned byte = Byte(source);
                                const bool low = (eax_ & 0xffu) != 0;
                                const unsigned sample = low ? byte & 15u : byte >> 4;
                                if (!low) ++source;
                                frame_.BlockNibbleSample() = sample;
                                eax_ = LowByte(eax_, low ? 0u : 1u);
                                term += 12;
                                Add(&frame_.BlockNibbleSample(), term - 12u,
                                    out + k * 4u, &frame_.Weight());
                            }
                            out += 16;
                        } while (--blocks != 0);
                    }
                    if (Signed(copied) < Signed(frame_.ValuesPerChannel())) {
                        const unsigned offsetNow = frame_.NibbleOutputOffset();
                        unsigned out = frame_.OutputBase() + (offsetNow + copied) * 4u;
                        unsigned left = frame_.ValuesPerChannel() - copied;
                        do {
                            const unsigned byte = Byte(source);
                            const bool low = (eax_ & 0xffu) != 0;
                            const unsigned sample = low ? byte & 15u : byte >> 4;
                            if (!low) ++source;
                            frame_.TailNibbleSample() = sample;
                            eax_ = LowByte(eax_, low ? 0u : 1u);
                            term += 12;
                            Add(&frame_.TailNibbleSample(), term - 12u, out,
                                &frame_.Weight());
                            out += 4;
                        } while (--left != 0);
                    }
                    const unsigned next = frame_.ChannelIndex() + 1u;
                    const unsigned nextCount = frame_.ChannelCount();
                    frame_.ChannelIndex() = next;
                    if (Signed(next) >= Signed(nextCount)) break;
                } while (true);
            }
            if ((eax_ & 0xffu) == 0) {
                ++source;
                eax_ = LowByte(eax_, 1);
            }
            const unsigned left = frame_.NibbleRowsRemaining() - 1u;
            frame_.NibbleRowsRemaining() = left;
            if (left == 0) break;
        } while (true);
    }

    AccumulationFrame frame_;
    unsigned table_;
    int from_;
    int upto_;
    unsigned self_;
    unsigned channels_;
    unsigned eax_;
};

unsigned QuantisedChannelAccumulator::Run(volatile unsigned* frame,
                                          unsigned table, int from,
                                          int upto, unsigned channels) {
    return Walk({frame}, table, from, upto, channels).Run();
}
}  // namespace nfs::anim
