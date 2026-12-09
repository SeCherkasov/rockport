#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00454A70: the prefix of a diagnostic line -- the record arrives in ebx,
// outside any convention (`mov edi,DWORD PTR [ebx+0x4]` is its third
// instruction and ebx is never written), then two words it prints and the
// buffer on the stack; cdecl, bare `ret`, answers the length sprintf
// (0x007C6100) wrote. The call site 0x00454BB5 loads ebx with the first
// argument at 0x00454B9F and reads the answer at 0x00454BBA.
NFS_PASS_EBX_CDECL_R(3, int, Prefix_454b90,
                     ([[maybe_unused]] const void* first,
                      [[maybe_unused]] const void* second,
                      [[maybe_unused]] char* buffer,
                      [[maybe_unused]] const void* record),
                     0x00454a70)

// The print hook at 0x0090DCDC: a cell in .data holding a cdecl function
// of one word (`add esp,0x4` after `call eax`).
using Print_454b90Fn = void(const char* line);

}  // namespace

// 0x00454B90, 146 bytes. Attrib_PrintHexDump_Dead: cdecl, five stack words,
// bare `ret`; no call site and no pointer to it remain in the image. The
// line is the prefix of 0x00454A70 followed by `count` bytes as lower-case
// hex, high nibble first ('0' + v up to nine, 'a' - 10 + v above: 0x30 and
// 0x57), closed with a zero and handed to the print hook when one is set.
// The line lives in a 0x400-byte frame buffer, as in the original.
void Attrib_PrintHexDump_Dead(const void* record, const void* first,
                              const void* second, const unsigned char* bytes,
                              unsigned count) {
    char buffer[0x400];
    const int written = Prefix_454b90(first, second, buffer, record);
    char* out = buffer + written;
    for (unsigned left = count; left != 0; --left) {
        const unsigned char value = *bytes;
        ++bytes;
        const unsigned high = static_cast<unsigned>(value >> 4);
        *out = static_cast<char>(high <= 9u ? high + 0x30u : high + 0x57u);
        ++out;
        const unsigned low = static_cast<unsigned>(value & 0xfu);
        *out = static_cast<char>(low <= 9u ? low + 0x30u : low + 0x57u);
        ++out;
    }
    Print_454b90Fn* const print = Global<Print_454b90Fn*>(NFS_AT(data_0090DCDC));
    *out = '\0';
    if (print != nullptr) {
        print(buffer);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00454b90, nfs::attrib::Attrib_PrintHexDump_Dead);
NFS_DIAGNOSTIC_CODE(0x00454b90, nfs::attrib::Attrib_PrintHexDump_Dead);
