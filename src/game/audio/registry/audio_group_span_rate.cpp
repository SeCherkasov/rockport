#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The original divides on the x87 stack and only then rounds the answer down
// to a float by storing it. `long double` is that stack on i386, so the
// arithmetic below rounds exactly where the original rounds and nowhere else.
//
// The divisor is read as *unsigned*: the original loads it with `fild` and
// adds 2^32 back when the word is negative, which is the 7.1 runtime's way of
// converting an unsigned int with no unsigned load in the instruction set.
inline float Ratio(int delta, unsigned divisor) {
    return static_cast<float>(static_cast<long double>(delta) /
                              static_cast<long double>(divisor));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x008298F0 -- the largest rate over one span of a stream's index, answered
// as an integer.
//
// cdecl, `ret` with no operand, one stack argument, and the answer is read by
// both callers. The original leaves it there through `_ftol` at 0x007C4B80,
// which truncates toward zero exactly as a C cast does.
//
// The world root is the pointer at 0x009C2964:
//   +0x18  the stream header; its byte at +0x0D is how many spans there are,
//          and the word at +0x38 is where the last span ends
//   +0x34  a table of span offsets, indexed by the argument
//   +0x3C  the samples, eight bytes apiece
//
// A span is found by reading its offset out of +0x34, following it into the
// header, and taking the word there as an index into the samples. The span
// ends where the next one begins, or -- for the last span -- at the header's
// own +0x38. Either end is then stepped back one sample, because the rate of a
// sample is measured against the one after it.
//
// The rate of a sample pair is the distance between their first words, shifted
// up seven places, over the divisor in between. The original unrolls four
// pairs at a time and finishes the remainder one at a time; both do the same
// arithmetic and both are written out here, because the unrolled turn carries
// the second word of each pair forward into the next rather than reading it
// twice.
//
// The comparison is `fcom` with the `test ah,5` / `jp` idiom, whose answer is
// "the running best is not below this rate" -- so an unordered pair keeps the
// best, and the plain `<` below matches it for every value the stream holds.
int AudioGroupRegistry::LargestSpanRate(int span) {
    float best = NFS_OBJ(sharedFloatZero);

    if (span < 0) {
        return 0;
    }

    void* root = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* header = At<unsigned char*>(root, 0x18);
    const int spans = header[0x0d];
    if (span >= spans) {
        return 0;
    }

    int* offsets = At<int*>(root, 0x34);
    unsigned char* found = header + offsets[span] * 4;
    if (found == nullptr) {
        return 0;
    }

    unsigned char* samples = At<unsigned char*>(root, 0x3c);
    unsigned char* cursor = samples + *reinterpret_cast<int*>(found) * 8;

    unsigned char* stop;
    const int next = span + 1;
    if (next >= spans) {
        stop = header + At<int>(header, 0x38);
    } else {
        unsigned char* after = header + offsets[next] * 4;
        if (after == nullptr) {
            stop = nullptr;
        } else {
            stop = samples + *reinterpret_cast<int*>(after) * 8;
        }
    }
    stop -= 8;

    const int pairs = (static_cast<int>(stop - cursor) + 7) / 8;
    if (pairs >= 4) {
        unsigned char* limit = stop - 0x18;
        do {
            int first = *reinterpret_cast<int*>(cursor + 0x00);
            int second = *reinterpret_cast<int*>(cursor + 0x08);
            float rate = Ratio((second - first) << 7,
                               *reinterpret_cast<unsigned*>(cursor + 0x04));
            if (best < rate) {
                best = rate;
            }

            first = second;
            second = *reinterpret_cast<int*>(cursor + 0x10);
            rate = Ratio((second - first) << 7,
                         *reinterpret_cast<unsigned*>(cursor + 0x0c));
            if (best < rate) {
                best = rate;
            }

            first = second;
            second = *reinterpret_cast<int*>(cursor + 0x18);
            rate = Ratio((second - first) << 7,
                         *reinterpret_cast<unsigned*>(cursor + 0x14));
            if (best < rate) {
                best = rate;
            }

            first = second;
            second = *reinterpret_cast<int*>(cursor + 0x20);
            rate = Ratio((second - first) << 7,
                         *reinterpret_cast<unsigned*>(cursor + 0x1c));
            if (best < rate) {
                best = rate;
            }

            cursor += 0x20;
        } while (cursor < limit);
    }

    while (cursor < stop) {
        const int first = *reinterpret_cast<int*>(cursor + 0x00);
        const int second = *reinterpret_cast<int*>(cursor + 0x08);
        const float rate = Ratio((second - first) << 7,
                                 *reinterpret_cast<unsigned*>(cursor + 0x04));
        if (best < rate) {
            best = rate;
        }
        cursor += 8;
    }

    return static_cast<int>(static_cast<long double>(best) +
                            static_cast<long double>(NFS_OBJ(sharedDoubleHalf)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008298f0, nfs::audio::AudioGroupRegistry::LargestSpanRate);
NFS_DIAGNOSTIC_CODE(0x008298f0, nfs::audio::AudioGroupRegistry::LargestSpanRate);
