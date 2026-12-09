#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/attrib/original_data/objects.h"

// The text form of the attribute system's debug print: the prefix of
// 0x00454A70 and then a string. Belongs next to attrib/printhexdump.cpp
// (0x00454B90, the hex-dump form).

namespace nfs::attrib {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00454A70: the prefix -- the record in ebx, then the number, the tag and
// the buffer on the stack; cdecl, bare `ret`, answers the length written.
NFS_PASS_EBX_CDECL_R(3, int, Prefix_454b30,
                     ([[maybe_unused]] int number,
                      [[maybe_unused]] const char* tag,
                      [[maybe_unused]] char* buffer,
                      [[maybe_unused]] const void* record),
                     0x00454a70u)

// The print hook at 0x0090DCDC: a cell in .data holding a cdecl function
// of one word.
using Print454b30Fn = void(const char* line);

}  // namespace

// 0x00454B30, 88 bytes. cdecl, four stack words, bare `ret`; no caller in
// the image. The prefix goes into a 0x400-byte frame buffer, the text is
// copied after it byte by byte with its terminator, and the line goes to
// the print hook when one is set (read after the copy).
void PrintText_454b30(const void* record, int number, const char* tag,
                      const char* text) {
    char buffer[0x400];
    const int written = Prefix_454b30(number, tag, buffer, record);
    ::nfs::CopyText(buffer + written, text);
    Print454b30Fn* const print = Global<Print454b30Fn*>(NFS_AT(data_0090DCDC));
    if (print != nullptr) {
        print(buffer);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00454b30, nfs::attrib::PrintText_454b30);
NFS_DIAGNOSTIC_CODE(0x00454b30, nfs::attrib::PrintText_454b30);
