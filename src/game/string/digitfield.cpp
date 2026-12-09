#include "core/hook.h"
#include "core/preserve.h"

// A right-aligned decimal field, from zMisc.obj, standing just before
// PrintToString_6541b0 (string/duration.cpp), which lays out the same kind
// of fields inline. No call site and no pointer to it remain in the image.

namespace nfs::string {
namespace {

// 0x00654170, 62 bytes. Writes `value` into the `width` characters ending
// at out[width - 1], last digit first, dividing by ten with `idiv` (signed)
// each turn. Unless `zeroFill` (bl) is set, a place whose digit is zero
// while the value left is below ten (signed `cmp ecx,0xa; jge`) becomes a
// space instead. Nothing is written when width is not positive (signed
// `jle`). cdecl, one stack word, bare `ret`; eax is left holding the last
// quotient and no caller exists to read it.
void DigitFieldBody_654170(int width, int value, unsigned char zeroFill,
                           char* out) {
    if (width <= 0) {
        return;
    }
    char* place = out + width - 1;
    int remaining = width;
    do {
        const int quotient = value / 10;
        const int digit = value % 10;
        if (zeroFill == 0u && digit == 0 && value < 10) {
            *place = ' ';
        } else {
            *place = static_cast<char>(digit + 0x30);
        }
        --place;
        value = quotient;
    } while (--remaining != 0);
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
// The width in eax (0x00654170), the value in ecx (0x00654181), the flag in
// bl (0x0065418B), the output as the one stack word (0x00654174).
NFS_TAKE_EAX_ECX_EBX_CDECL_R(1, void, DigitField_654170,
                             ([[maybe_unused]] int width,
                              [[maybe_unused]] int value,
                              [[maybe_unused]] unsigned char zeroFill,
                              [[maybe_unused]] char* out),
                             DigitFieldBody_654170)

}  // namespace nfs::string

NFS_BIND_CODE(0x00654170, nfs::string::DigitField_654170);
NFS_DIAGNOSTIC_CODE(0x00654170, nfs::string::DigitField_654170);
