#include "game/string/string.h"
#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/string/numbers/integer_parser.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// Batch 15, eleventh file.

namespace nfs::net {

// ---------------------------------------------------------------------------
// 0x00852A50 -- reads a table of rows out of a parsed document into an array.
//
// cdecl, `ret` with no operand, three stack arguments, and the answer is read:
// the number of rows filled. It opens with the /GS cookie, which is a check on
// our own frame and is dropped rather than reproduced.
//
//   +0x04  the document
//   +0x08  the array of rows, 0xD8 bytes apiece
//   +0x0C  how many rows the array holds
//
// The row count is the document's own "COUNT" field, clamped down to the
// array's capacity -- and only down: a document that declares fewer rows than
// the array holds gives the smaller number, and a negative one is answered as
// it stands, before the loop is entered at all.
//
// Row layout, and the offsets are the original's: the array pointer is stepped
// forward by 0x28 before the loop, so the first field of a row lies at -0x28
// from the cursor and the row's own stride is 0xD8.
//   -0x28  a number, parsed out of field 0
//   -0x24  0x24 bytes of text, field 1
//   +0x00  0x84 bytes of text, field 2
//   +0x84  0x24 bytes of text, field 3
//   +0xA8  a number, parsed out of field 4
//   +0xAC  a number, parsed out of field 5
//
// A row whose record cannot be found ends the walk early and the answer is how
// many rows were filled before it, not the count that was asked for.
int ReadRowTable_852a50(void* document, void* rows, int capacity) {
    const char* const countField = ::nfs::net::ParameterLookup::Find(
        static_cast<const char*>(document), reinterpret_cast<const char*>(NFS_AT(rdata_008B6EB8)));
    int count = ::nfs::str::ParseInt(countField, 0);
    if (count >= capacity) {
        count = capacity;
    }
    if (count <= 0) {
        return count;
    }

    char text[0x100];
    unsigned char* row = static_cast<unsigned char*>(rows) + 0x28;

    for (int index = 0; index < count; ++index, row += 0xd8) {
        void* record = static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::FindNumbered(
            reinterpret_cast<const char*>(document), reinterpret_cast<const char*>(reinterpret_cast<const void*>(NFS_AT(rdata_008B7100, 0x8))), index)));
        if (record == nullptr) {
            return index;
        }

        const str::EscapedFields fields(static_cast<const char*>(record), ',');
        fields.Read(0, text, 0x100,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        *reinterpret_cast<int*>(row - 0x28) = ::nfs::str::numbers::IntegerParser::Decimal32(text);

        fields.Read(1, reinterpret_cast<char*>(row - 0x24), 0x24,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        fields.Read(2, reinterpret_cast<char*>(row), 0x84,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        fields.Read(3, reinterpret_cast<char*>(row + 0x84), 0x24,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

        fields.Read(4, text, 0x100,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        *reinterpret_cast<int*>(row + 0xa8) = ::nfs::str::numbers::IntegerParser::Decimal32(text);

        fields.Read(5, text, 0x100,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        *reinterpret_cast<int*>(row + 0xac) = ::nfs::str::numbers::IntegerParser::Decimal32(text);
    }

    return count;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852a50, nfs::net::ReadRowTable_852a50);
NFS_DIAGNOSTIC_CODE(0x00852a50, nfs::net::ReadRowTable_852a50);
