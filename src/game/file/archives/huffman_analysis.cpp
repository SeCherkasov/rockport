#include "game/file/archives/huffman_encoder.h"
#include "game/file/archives/huffman_tree.h"
#include "game/file/archives/huffman_code_cost.h"
#include "core/fill.h"
#include "core/original.h"
namespace nfs::file {
namespace {
constexpr unsigned kWindow = 0x7530u;
constexpr unsigned kNoCost = 0x7d00u;
// Address arithmetic is deliberate: the native gap/delta walks may cross
// from counts into differences. No C++ array bound is imposed on that walk.
typedef unsigned __attribute__((may_alias)) HuffmanWord;
class Plane {
public:
    explicit Plane(volatile unsigned* words) : address(reinterpret_cast<unsigned>(words)) {}
    volatile HuffmanWord& operator[](unsigned index) const {
        return *reinterpret_cast<volatile HuffmanWord*>(address + index * 4u);
    }
    operator unsigned*() const { return reinterpret_cast<unsigned*>(address); }
private:
    unsigned address;
};

class FrequencyAnalysis {
public:
    FrequencyAnalysis(void* context, const volatile unsigned* words)
        : self(context), state(*static_cast<volatile HuffmanEncoderState*>(context)),
          incoming(words), count(state.counts), step(state.differences),
          runs(state.runs), width(state.widths) {}
    void Run() {
        CountSource(); ChooseEscapeAndDeltas(); RecountEncodedSource();
        LimitWidths(); BuildCanonicalCodes();
    }
private:
    void CountSource() {


        ::nfs::ZeroWordsBlock(count, 0x300u);

        // The first walk: every byte is counted, every difference between
        // neighbours is counted, and a byte that repeats the one before it opens
        // a run whose length is counted instead. The run stops at the first byte
        // that differs -- and that byte is the one the counting below sees.
        {
            const unsigned char* read = state.sourceBegin;
            const unsigned char* const end =
                state.sourceEnd;
            unsigned total = 0;
            unsigned previous = 0x100u;

            while (read < end) {
                unsigned symbol = *read++;
                total += symbol;

                if (symbol == previous) {
                    const unsigned char* stop = read + kWindow;
                    if (stop > end) {
                        stop = end;
                    }
                    unsigned length = 0;
                    while (read < stop) {
                        symbol = *read;
                        ++length;
                        ++read;
                        total += symbol;
                        if (symbol != previous) {
                            break;
                        }
                    }
                    if (length >= 0xffu) {
                        ++runs[0];
                    } else {
                        ++runs[length];
                    }
                }

                ++count[symbol];
                ++step[(symbol - previous) & 0xffu];
                previous = symbol;
            }

            if (runs[0] == 0) {
                runs[0] = 1;
            }
            state.byteSum = total;
        }

    }
    void ChooseEscapeAndDeltas() {
        // The two widest runs of symbols nobody uses. The widest becomes the
        // escape, the second one becomes the place the differences go.
        unsigned least = 0;
        spare = 0;
        state.escapeLength = 0;
        state.deltaLength = 0;
        for (unsigned symbol = 0; symbol < 0x100u; ++symbol) {
            unsigned here = count[symbol];
            const unsigned start = symbol;
            unsigned length = 0;

            if (here < count[least]) {
                least = symbol;
            }
            spare = 0;

            if (here == 0) {
                while (symbol < 0x100u) {
                    here = count[symbol + 1u];
                    ++length;
                    ++symbol;
                    if (here != 0) {
                        break;
                    }
                }
                spare = length;
            }

            if (length >= state.deltaLength) {
                const unsigned best = state.escapeLength;
                state.deltaStart = start;
                state.deltaLength = length;
                if (length >= best) {
                    state.deltaStart = state.escapeStart;
                    state.deltaLength = best;
                    state.escapeStart = start;
                    state.escapeLength = length;
                }
            }
        }

        // What the option bits do to the two runs. The body tests the bits of the
        // negated word, which is how the original reads them, so the sense here
        // is "the bit is clear".
        const unsigned options = incoming[0];
        wantEscape = options & 0x20u;
        if (wantEscape != 0 && state.escapeLength == 0) {
            state.escapeLength = 1;
            state.escapeStart = least;
        }

        inverted = ~options;
        if ((inverted & 2u) != 0) {
            if (state.escapeLength > 1u) {
                state.escapeLength = 1;
            }
            if ((inverted & 1u) != 0) {
                state.escapeLength = 0;
            }
        }

        if ((inverted & 4u) != 0) {
            state.deltaLength = 0;
        } else {
            if (state.deltaLength > 0xau) {
                const unsigned secondStart = state.deltaStart;
                const unsigned escapeStart = state.escapeStart;
                const unsigned escapeLength = state.escapeLength;
                const unsigned secondLength = state.deltaLength;
                state.escapeStart = secondStart;
                spare = escapeLength;
                state.escapeLength = secondLength;
                state.deltaStart = escapeStart;
                state.deltaLength = escapeLength;
            }

            const unsigned escapeLength = state.escapeLength;
            const unsigned secondLength = state.deltaLength;
            if ((escapeLength << 2) < secondLength) {
                const unsigned quarter = secondLength >> 2;
                const unsigned rest = secondLength - quarter;
                state.escapeLength = quarter;
                state.deltaLength = rest;
                state.escapeStart = state.deltaStart + rest;
            }
        }

        // The differences worth a slot are folded into the second run: the ones
        // that go up at its even places, the ones that go down at its odd ones.
        threshold = 0;
        if (state.deltaLength != 0) {
            unsigned span = state.deltaLength;
            const int below = -(static_cast<int>(span) / 2);
            span = static_cast<unsigned>(static_cast<int>(span) + below);
            state.deltaLow = below;
            threshold = state.remainingBytes / 100u;
            state.deltaHigh = span;

            for (unsigned k = 1u; k <= state.deltaHigh; ++k) {
                const unsigned seen = step[k];
                if (seen > threshold) {
                    count[state.deltaStart + 2u * k - 2u] = seen;
                }
            }
            for (unsigned k = 1u;
                 k <= static_cast<unsigned>(-state.deltaLow); ++k) {
                const unsigned seen = step[0x100u - k];
                if (seen > threshold) {
                    count[state.deltaStart + 2u * k - 1u] = seen;
                }
            }

            // The tail of the second run that stayed empty is given back, and if
            // the escape run began right behind it, it grows by as much.
            unsigned last = 0;
            spare = 0;
            if (state.deltaLength != 0) {
                const unsigned span2 = state.deltaLength;
                const volatile unsigned* walk = &count[state.deltaStart];
                for (unsigned k = 0; k < span2; ++k) {
                    if (walk[k] != 0) {
                        last = k;
                    }
                }
                spare = last;
            }

            const unsigned tail = state.deltaLength - last - 1u;
            const unsigned kept = state.deltaLength - tail;
            state.deltaLength = kept;
            if (state.escapeStart ==
                state.deltaStart + kept + tail) {
                state.escapeStart -= tail;
                state.escapeLength += tail;
            }

            const int below2 = -(static_cast<int>(kept) / 2);
            state.deltaLow = below2;
            state.deltaHigh =
                static_cast<unsigned>(static_cast<int>(kept) + below2);
        }

        // The run lengths are folded into the escape run the same way.
        if (state.escapeLength != 0) {
            for (unsigned k = 0; k < state.escapeLength; ++k) {
                count[state.escapeStart + k] = runs[k];
            }
        }

        HuffmanTreeBuilder::Build(self);

        // A slot of the escape run that costs more to spell out than the writer
        // would spend on it is given up.
        if (state.escapeLength > 1u) {
            for (unsigned k = 1u; k < state.escapeLength; ++k) {
                unsigned radix = k - 1u;
                if (radix > 8u) {
                    radix = 8u;
                }
                const unsigned slot = state.escapeStart + k;
                if (count[slot] == 0) {
                    continue;
                }
                const unsigned cost = static_cast<unsigned>(
                    HuffmanCodeCost::Evaluate(self, k, radix));
                const unsigned own = width[slot];
                if (cost <= own || (cost - own) * count[slot] < (k >> 1)) {
                    count[slot] = 0;
                }
            }
        }

    }
    void RecountEncodedSource() {
        // The counts the tree was built from are put aside and the three arrays
        // are emptied: the second walk fills them again, and this time it knows
        // what every symbol costs.
        for (unsigned k = 0; k < 0x100u; ++k) {
            saved[k] = count[k];
            count[k] = 0;
            step[k] = 0;
            runs[k] = 0;
        }

        {
            const unsigned char* read = state.sourceBegin;
            unsigned previous = 0x100u;

            while (read < state.sourceEnd) {
                unsigned symbol = *read++;

                if (symbol == previous) {
                    const unsigned char* const end =
                        state.sourceEnd;
                    const unsigned char* stop = read + kWindow;
                    if (stop > end) {
                        stop = end;
                    }
                    unsigned length = 0;
                    spare = 0;
                    while (read < stop) {
                        symbol = *read;
                        ++read;
                        ++length;
                        if (symbol != previous) {
                            break;
                        }
                    }
                    spare = length;

                    const unsigned plain = width[previous] * length;
                    unsigned escape = kNoCost;
                    unsigned split = kNoCost;

                    const unsigned escapeLength = state.escapeLength;
                    if (escapeLength != 0) {
                        const unsigned escapeStart = state.escapeStart;
                        if (saved[escapeStart] != 0) {
                            escape = 0x14u;
                            if (spare < 0xfcu) {
                                escape = width[escapeStart] +
                                         Plane(state.classBits)[spare] *
                                             2u +
                                         3u;
                            }
                        }
                        if (escapeLength > 1u) {
                            unsigned rest = spare;
                            unsigned acc = 0;
                            unsigned divisor = escapeLength - 1u;
                            unsigned slot = escapeStart + divisor;
                            while (divisor != 0) {
                                if (saved[slot] != 0) {
                                    const unsigned times = rest / divisor;
                                    acc += width[slot] * times;
                                    rest -= times * divisor;
                                }
                                --divisor;
                                --slot;
                            }
                            split = rest != 0 ? kNoCost : acc;
                        }
                    }

                    if (plain <= escape && plain <= split) {
                        count[previous] += spare;
                    } else if (escape < split) {
                        ++count[state.escapeStart];
                    } else {
                        unsigned divisor = state.escapeLength - 1u;
                        unsigned rest = spare;
                        while (divisor != 0) {
                            const unsigned slot =
                                state.escapeStart + divisor;
                            if (saved[slot] != 0) {
                                const unsigned times = rest / divisor;
                                rest -= times * divisor;
                                count[slot] += times;
                            }
                            --divisor;
                        }
                    }
                }

                if (state.deltaLength == 0) {
                    ++count[symbol];
                } else {
                    const int rise = static_cast<int>(symbol) -
                                     static_cast<int>(previous);
                    unsigned prefer = 0;
                    unsigned slot = 0;
                    bool inside = rise <= state.deltaHigh &&
                                  rise >= state.deltaLow;
                    if (inside) {
                        const unsigned base = state.deltaStart;
                        slot = symbol >= previous
                                   ? base + static_cast<unsigned>(rise) * 2u - 2u
                                   : base + (previous - symbol) * 2u - 1u;
                        if (saved[slot] <= threshold) {
                            inside = false;
                        }
                    }
                    if (inside) {
                        if (saved[symbol] < 4u) {
                            prefer = 1;
                        }
                        if (width[slot] < width[symbol]) {
                            ++prefer;
                        } else if (width[slot] == width[symbol] &&
                                   count[slot] > count[symbol]) {
                            ++prefer;
                        }
                    }
                    if (inside && prefer != 0) {
                        ++count[slot];
                    } else {
                        ++count[symbol];
                    }
                }

                previous = symbol;
            }
        }

        if (wantEscape != 0) {
            ++count[state.escapeStart];
        }

        HuffmanTreeBuilder::Build(self);

    }
    void LimitWidths() {
        const unsigned initialLimit = incoming[1];
        state.appliedWidthLimit = 0;

        // Nothing may cost more than the limit. The widest symbol in use and the
        // widest one still under the limit swap a bit of width between them, over
        // and over, until the widest is under it too.
        if (initialLimit < 0x63u) {
            unsigned widest = spare;
            for (;;) {
                unsigned most = 0;
                unsigned previousWidest = 0;
                for (unsigned k = 0; k < 0x100u; ++k) {
                    if (count[k] != 0 && width[k] >= most) {
                        previousWidest = widest;
                        widest = k;
                        most = width[k];
                    }
                }
                spare = widest;
                const unsigned heldLimit = incoming[1];
                if (most <= heldLimit) {
                    break;
                }

                // The first symbol in use whose width is already under the limit.
                unsigned pick = 0;
                while (pick < 0x100u) {
                    if (count[pick] != 0 && width[pick] < heldLimit) {
                        break;
                    }
                    ++pick;
                }

                // And then the widest of those.
                for (unsigned k = pick; k < 0x100u; ++k) {
                    if (count[k] == 0 || width[k] >= incoming[1]) {
                        continue;
                    }
                    if (width[k] > width[pick]) {
                        pick = k;
                    }
                }

                const unsigned grown = width[pick] + 1u;
                width[pick] = grown;
                const unsigned publishedLimit = incoming[1];
                width[widest] = grown;
                --width[previousWidest];
                state.appliedWidthLimit = publishedLimit;
            }
        }

        if ((inverted & 8u) != 0) {
            ::nfs::FillWords(width, 8u, 0x100u);
        }

    }
    void BuildCanonicalCodes() {
        // How many symbols got each width, and then the symbols themselves in
        // width order, and then the canonical code of each one.
        ::nfs::ZeroWordsBlock(Plane(state.widthCounts), 0x11u);
        for (unsigned k = 0; k < 0x100u; ++k) {
            if (width[k] <= 0x10u) {
                ++Plane(state.widthCounts)[width[k]];
            }
        }

        unsigned placed = 0;
        unsigned widest = 0;
        for (unsigned bits = 1u; bits <= 0x10u; ++bits) {
            if (Plane(state.widthCounts)[bits] == 0) {
                continue;
            }
            for (unsigned k = 0; k < 0x100u; ++k) {
                if (width[k] == bits) {
                    Plane(state.symbolsByWidth)[placed] = k;
                    ++placed;
                }
            }
            widest = bits;
        }
        state.widestCode = widest;

        unsigned code = 0;
        unsigned reached = 0;
        for (unsigned k = 0; k < state.symbolCount; ++k) {
            const unsigned symbol = Plane(state.symbolsByWidth)[k];
            const unsigned bits = width[symbol];
            if (reached < bits) {
                unsigned rise = bits - reached;
                reached += rise;
                do {
                    code <<= 1;
                } while (--rise != 0);
            }
            Plane(state.codes)[symbol] = code;
            ++code;
        }    }
    void* self;
    volatile HuffmanEncoderState& state;
    const volatile unsigned* incoming;
    Plane count, step, runs, width;
    unsigned saved[256];
    unsigned spare = 0, wantEscape = 0, inverted = 0, threshold = 0;
};
}
__attribute__((noipa)) void HuffmanEncoder::AnalyzeIncoming(void* context,
    const volatile unsigned* incoming) { FrequencyAnalysis(context, incoming).Run(); }
void HuffmanEncoder::Analyze(void* context, unsigned options, unsigned widthLimit) {
    volatile unsigned incoming[2] = {options, widthLimit};
    AnalyzeIncoming(context, incoming);
}
}
