#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"



// A hex dump whose output line was compiled away. Nothing calls the body
// and no table holds it; it is placed in string by content -- it formats
// text into a line buffer and does nothing else.

namespace nfs::string {
namespace {

// 0x007C6100 -- sprintf, cdecl, variadic.

const char* const kOffsetFormat = reinterpret_cast<const char*>(NFS_AT(rdata_008A3338));
constexpr char kByteFormat[] = "%02x";

}  // namespace

// 0x0084BC00, 172 bytes. Formats `length` bytes as a hex dump, 32 bytes a
// line, into a local line buffer that nobody reads afterwards (the print
// of each finished line is not in the build). The line opens with the
// offset ("%04x", 0x008A3338) at the buffer's start, the bytes ("%02x",
// 0x008C6F28) follow from +0x10, a space after the sixteenth, and the
// cursor is dropped after the thirty-second so the next byte opens a new
// line. The counter runs 0x11 ahead of the index (edi), and both line
// tests are signed `% 32` of it (`and 0x8000001f; jns`): the space after
// counter % 32 == 0, the new line after (counter - 0x10) % 32 == 0.
//
// The buffer is the original's 0x90 bytes below its cookie; the security
// cookie is not reproduced (see net/paramtext.cpp). Cdecl, two words,
// bare `ret`.
void HexDump_84bc00(const unsigned char* data, int length) {
    char line[0x90];
    char* cursor = nullptr;
    for (int counter = 0x11; counter - 0x11 < length; ++counter) {
        if (cursor == nullptr) {
            ::nfs::str::format::PrintfFormatter::PrintBuffer(line, kOffsetFormat,
                                                       counter - 0x11);
            cursor = line + 0x10;
        }
        ::nfs::str::format::PrintfFormatter::PrintBuffer(
            cursor, kByteFormat, static_cast<unsigned>(data[counter - 0x11]));
        cursor += 2;
        if (counter % 32 == 0) {
            *cursor = ' ';
            ++cursor;
        }
        if ((counter - 0x10) % 32 == 0) {
            cursor = nullptr;
        }
    }
}

}  // namespace nfs::string

NFS_BIND_CODE(0x0084bc00, nfs::string::HexDump_84bc00);
NFS_DIAGNOSTIC_CODE(0x0084bc00, nfs::string::HexDump_84bc00);
