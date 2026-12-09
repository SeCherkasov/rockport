#include "game/string/byte_string.h"
#include "game/string/numbers/integer_parser.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// TakeText, EA library unit 24.

namespace nfs::net {
// 0x00842B10, 45 bytes. Copies the text at +8 of the record into the
// caller's buffer when one is given (0x0083A630, cdecl: destination, size,
// source), then hands +8 to 0x007C6380 (cdecl, one word) and answers what
// it answers. cdecl, ret.
using CopyBounded842b10Fn = int(char* destination, int size,
                                const char* source);

unsigned TakeText_842b10(void* record, char* buffer, int size) {
    char* const text = static_cast<char*>(record) + 8;
    if (buffer != nullptr) {
        ::nfs::str::bytes::CopyTerminated(buffer, size, text);
    }
    return ::nfs::str::numbers::IntegerParser::Decimal32(text);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842b10, nfs::net::TakeText_842b10);
NFS_DIAGNOSTIC_CODE(0x00842b10, nfs::net::TakeText_842b10);
