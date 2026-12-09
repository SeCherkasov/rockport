#include "game/net/parameters/parameter_text_editor.h"
#include "game/string/parameter_byte_maps.h"
#include "game/net/parameters/parameter_slot.h"
#include "game/runtime/integer_shifts.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// PutHex64, EA library unit 23.



namespace nfs::sweep17 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0083AA90. A signed 64-bit value written into a named slot. Small values --
// anything strictly between -10000 and 10000 -- go to the decimal writer at
// 0x0083A980. Anything else is written as a '$' and hexadecimal digits, with a
// '-' in front when it was negative.
//
// The digits come off the value four bits at a time through the runtime's own
// signed 64-bit shift, which is what the original calls; the loop runs while
// the value is still positive as a signed 64-bit number.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
int PutHex64_83aa90(char* text, int capacity, const char* name,
                    long long value) {
    if (value > -10000LL && value < 10000LL) {
        return ::nfs::net::ParameterTextEditor::PutInteger(text, capacity, name,
                                           static_cast<int>(value));
    }

    char digits[19];
    char* cursor = digits + 18;
    *cursor = '\0';

    int negative = 0;
    if (value < 0) {
        // 0x0083AAFC..0x0083AB01 negates the raw pair modulo 2^64.
        value = __builtin_bit_cast(long long,
            0ull - __builtin_bit_cast(unsigned long long, value));
        negative = 1;
    }

    const char* const table = ::nfs::str::parameter_bytes::HexDigits();
    if (value > 0) {
        do {
            *--cursor = table[static_cast<unsigned>(value) & 0xfu];
            value = nfs::runtime::ShiftRightSigned64(
                static_cast<unsigned>(value),
                __builtin_bit_cast(int, static_cast<unsigned>(
                    static_cast<unsigned long long>(value) >> 32)),
                4u);
        } while (value > 0);
    } else {
        *--cursor = '0';
    }
    *--cursor = '$';
    if (negative != 0) {
        *--cursor = '-';
    }

    char* out = ::nfs::net::ReserveParameterSlot(
        text, capacity, name, static_cast<int>((digits + 18) - cursor));
    if (out == nullptr) {
        return -1;
    }
    while (*cursor != '\0') {
        *out = *cursor;
        ++out;
        ++cursor;
        __asm__("" : "+r"(cursor));
    }
    if (Global<int>(NFS_AT(data_0090D314)) != 0 && name != nullptr) {
        *out = NFS_OBJ(data_0090D2D0, .field_00[64]);
        ++out;
    }
    *out = '\0';
    return static_cast<int>(out - text);
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x0083aa90, nfs::sweep17::PutHex64_83aa90);
NFS_DIAGNOSTIC_CODE(0x0083aa90, nfs::sweep17::PutHex64_83aa90);
