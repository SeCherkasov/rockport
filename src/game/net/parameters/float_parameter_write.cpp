#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_slot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char SeparatorCharacter() { return NFS_OBJ(data_0090D2D0, .field_00[64]); }
inline int SeparatorWidth() { return Global<int>(NFS_AT(data_0090D314)); }

// The complete numeric chain and its scratch remain in the public operation.
// Publication borrows that counted spelling until the public method returns.
struct FloatParameterPublication {
    char* text;
    const char* name;
    char* start;
    int length;
    char* out;

    bool ReserveValue(int capacity) {
        out = ::nfs::net::ReserveParameterSlot(text, capacity, name, length);
        return out != nullptr;
    }

    __attribute__((optimize("no-tree-loop-distribute-patterns")))
    void CopyCounted() {
        // The scratch has no terminator: copy exactly the rendered count.
        for (int taken = 0; taken < length; ++taken) {
            out[taken] = start[taken];
        }
        out += length;
    }

    int Publish() {
        if (SeparatorWidth() != 0 && name != nullptr) {
            *out = SeparatorCharacter();
            ++out;
        }
        *out = '\0';
        return static_cast<int>(out - text);
    }
};

}  // namespace

// 0x0083BF00. Put a float under a name as a decimal with up to four places.
//
// The integer part comes out of the magnitude and the divide-by-ten loop; the
// fraction out of the magnitude times ten thousand, taken modulo ten thousand,
// and printed a digit at a time as (rest / 1000) % 10 with the rest multiplied
// by ten and taken modulo ten thousand again. That loop runs while the rest is
// not zero, so trailing zeros never appear and at least one place always does.
//
// The sign is decided twice off the same comparison against the 0.0 at
// 0x00890968 -- once to take the magnitude and once to write the '-'. The
// original spells both as `fcomp; fnstsw; test ah,5; jp`, where the parity of
// the two status bits stands in for "not below"; NaN is the one input where
// that reading and ours part company.
//
// The two conversions are GCC's, not the CRT's _ftol at 0x007C4B80: that one
// has no C spelling -- its argument arrives on the x87 stack -- and ours is
// naked for exactly that reason. Both truncate toward zero, which is all this
// asks of them.
int ParameterTextEditor::PutFloat(char* text, int capacity, const char* name,
                                  float value) {
    char scratch[0x40];
    char* const point = scratch + 0x20;

    const float magnitude = value < 0.0f ? -value : value;

    char* start = point;
    unsigned whole = static_cast<unsigned>(static_cast<long long>(magnitude));
    if (whole != 0u) {
        do {
            *--start = static_cast<char>('0' + whole % 10u);
            whole /= 10u;
        } while (whole != 0u);
    }
    if (start == point) {
        *--start = '0';
    }
    if (value < 0.0f) {
        *--start = '-';
    }

    *point = '.';
    char* end = point + 1;

    unsigned rest =
        static_cast<unsigned>(static_cast<long long>(magnitude * 10000.0f)) %
        10000u;
    do {
        *end = static_cast<char>('0' + (rest / 1000u) % 10u);
        ++end;
        rest = (rest * 10u) % 10000u;
    } while (rest != 0u);

    const int length = static_cast<int>(end - start);
    FloatParameterPublication write{text, name, start, length};
    if (!write.ReserveValue(capacity)) {
        return -1;
    }
    write.CopyCounted();
    return write.Publish();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083bf00, nfs::net::ParameterTextEditor::PutFloat);
NFS_DIAGNOSTIC_CODE(0x0083bf00, nfs::net::ParameterTextEditor::PutFloat);
