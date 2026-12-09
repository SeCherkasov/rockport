#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ToLong(const char* text);
}  // namespace nfs::str



namespace nfs::script {

namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// A word read that is a copy of the bytes rather than an access through a
// type, the mirror of ::nfs::StoreWord. The records these move hold floats,
// and reading them as `unsigned` lvalues would be the same aliasing fault the
// store side avoids.
inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

}  // namespace

// 0x00461020, bStrToLong's neighbour and EA's own bStrToFloat. A sign, digits,
// a point and more digits, and an optional exponent after an e -- read by hand,
// with no library anywhere in it.
//
// Two things in it are not the obvious way of writing it, and both are kept.
//
// The first is the nudge. The fraction is rounded down to a single and then, if
// it came out anything but nought, its bit pattern is incremented by one -- the
// next number a single can hold. It is done on the bits, through the same stack
// slot the digit went through, which is why both halves of it go through memcpy
// here: written as a word and read as a number at one address is exactly the
// pair the compiler is allowed to assume cannot happen.
//
// The second is the exponent. Powers of ten are not taken from a table but
// multiplied one at a time, eight to a turn while eight or more are left and
// singly after that -- so a large exponent costs time rather than accuracy, and
// a negative one multiplies by a tenth rather than dividing by ten. A tenth is
// not exactly a tenth, so the two are not the same answer.
//
// Everything stays on the coprocessor's stack at full width until the end, and
// nothing rounds it to a single on the way out; the caller gets what the
// register holds.
long double bStrToFloat_461020(const char* text) {
    const char* at = text;
    bool negative = false;
    if (*at == '-') {
        negative = true;
        ++at;
    } else if (*at == '+') {
        ++at;
    }

    long double value = Constant(NFS_AT_INT(sharedFloatZero));
    for (;;) {
        const char letter = *at;
        if (letter < '0' || letter > '9') {
            break;
        }
        ++at;
        value = value * Constant(NFS_AT_INT(earlySharedFloatTen)) + (letter - '0');
    }

    if (*at == '.') {
        long double fraction = Constant(NFS_AT_INT(sharedFloatZero));
        long double scale = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        for (;;) {
            const char letter = at[1];
            ++at;
            if (letter < '0' || letter > '9') {
                break;
            }
            scale *= Constant(NFS_AT_INT(earlySharedFloat0p1));
            fraction += static_cast<long double>(letter - '0') * scale;
        }

        const float rounded = static_cast<float>(fraction);
        if (fraction != Constant(NFS_AT_INT(sharedFloatZero))) {
            const unsigned bits = LoadWord(&rounded, 0) + 1u;
            float nudged;
            ::nfs::StoreWord(&nudged, 0, bits);
            value += nudged;
        } else {
            value += fraction;
        }
    }

    if (*at == 'e' || *at == 'E') {
        ++at;
        int power = ::nfs::Named<int(const char*)>(&::nfs::str::ToLong)(at);
        long double scale = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

        if (power >= 8) {
            int groups = static_cast<int>(
                             (static_cast<unsigned>(power - 8) >> 3)) + 1;
            power -= groups * 8;
            do {
                --groups;
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
            } while (groups != 0);
        }

        if (power > 0) {
            do {
                --power;
                scale *= Constant(NFS_AT_INT(earlySharedFloatTen));
            } while (power != 0);
        } else if (power < 0) {
            power = -power;
            do {
                --power;
                scale *= Constant(NFS_AT_INT(earlySharedFloat0p1));
            } while (power != 0);
        }

        value *= scale;
    }

    if (negative) {
        value = -value;
    }
    // Not narrowed: 0x00461156 is `fchs` and 0x00461158 is `ret`, so what the
    // caller reads is the register, not a four-byte cell.
    return value;
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00461020, nfs::script::bStrToFloat_461020);
NFS_DIAGNOSTIC_CODE(0x00461020, nfs::script::bStrToFloat_461020);
