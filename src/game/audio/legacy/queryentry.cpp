#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.





// QueryEntry, EA library unit 22.

namespace nfs::audio {
// 0x0082FD10, 52 bytes. Describes an entry (0x0082FA40, cdecl, the entry
// and a 0x1C-byte local record) and answers the record's word at +0x10,
// storing its word at +4 through the second argument when that is not
// null. A negative answer from the describer (jge at 0x0082FD28) gives -1
// and stores 0. cdecl, ret.
using Describe82fd10Fn = int(const void* entry, void* record);

int QueryEntry_82fd10(const void* entry, unsigned* second) {
    unsigned record[7];
    static_assert(sizeof record == 0x1c);
    int answer = -1;
    unsigned word = 0;
    if (::nfs::CodeAt<Describe82fd10Fn>(0x0082fa40u)(entry, record) >= 0) {
        answer = static_cast<int>(record[4]);
        word = record[1];
    }
    if (second != nullptr) {
        *second = word;
    }
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082fd10, nfs::audio::QueryEntry_82fd10);
NFS_DIAGNOSTIC_CODE(0x0082fd10, nfs::audio::QueryEntry_82fd10);
