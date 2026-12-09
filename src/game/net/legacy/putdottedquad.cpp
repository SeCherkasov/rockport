#include "game/net/parameters/parameter_slot.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// PutDottedQuad, EA library unit 23.


namespace nfs::sweep17 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0083ADC0. A dotted quad written into a named slot, most significant byte
// first, each byte in decimal with no leading zeroes.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
int PutDottedQuad_83adc0(char* text, int capacity, const char* name,
                         unsigned value) {
    char quad[16];
    char* cursor = quad;

    for (int shift = 24; shift >= 0; shift -= 8) {
        unsigned char part = static_cast<unsigned char>((value >> shift) & 0xffu);
        if (part > 9u) {
            if (part > 0x63u) {
                *cursor = static_cast<char>('0' + part / 100u);
                ++cursor;
                part = static_cast<unsigned char>(part % 100u);
            }
            *cursor = static_cast<char>('0' + part / 10u);
            ++cursor;
            part = static_cast<unsigned char>(part % 10u);
        }
        *cursor = static_cast<char>('0' + part);
        ++cursor;
        if (shift != 0) {
            *cursor = '.';
            ++cursor;
        }
    }
    *cursor = '\0';

    char* out = ::nfs::net::ReserveParameterSlot(
        text, capacity, name, static_cast<int>(cursor - quad));
    if (out == nullptr) {
        return -1;
    }

    const char* source = quad;
    while (*source != '\0') {
        *out = *source;
        ++out;
        ++source;
        __asm__("" : "+r"(source));
    }
    if (Global<int>(NFS_AT(data_0090D314)) != 0 && name != nullptr) {
        *out = NFS_OBJ(data_0090D2D0, .field_00[64]);
        ++out;
    }
    *out = '\0';
    return static_cast<int>(out - text);
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x0083adc0, nfs::sweep17::PutDottedQuad_83adc0);
NFS_DIAGNOSTIC_CODE(0x0083adc0, nfs::sweep17::PutDottedQuad_83adc0);
