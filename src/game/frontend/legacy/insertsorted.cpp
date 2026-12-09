#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::dead {
void NFS_THISCALL InsertGap_5ae600(void* self, int at);
}  // namespace nfs::dead



// InsertSorted, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005AE690, 85 bytes. Sorted insert into an array of 0xC-byte entries
// (count at +0x0, entries at +0x4, key at +0x8 of each): the place is the
// first entry whose key is above the new one (unsigned), 0x005AE600
// (thiscall, `ret 0x4`) opens a gap there, and the two words and the key
// are stored, the array re-read before each. thiscall, `ret 0xc`, answers
// the place.
using Gap5ae690Fn = void NFS_THISCALL(void* self, int at);

int NFS_THISCALL InsertSorted_5ae690(void* self, unsigned first,
                                     unsigned second, unsigned key) {
    const int count = At<int>(self, 0x0);
    int at = 0;
    if (count > 0) {
        unsigned char* entry = At<unsigned char*>(self, 0x4) + 8;
        while (At<unsigned>(entry, 0x0) <= key) {
            ++at;
            entry += 0xc;
            if (at >= count) {
                break;
            }
        }
    }
    ::nfs::Named<Gap5ae690Fn>(&::nfs::dead::InsertGap_5ae600)(self, at);
    const unsigned offset = static_cast<unsigned>(at) * 0xcu;
    At<unsigned>(At<unsigned char*>(self, 0x4), offset) = first;
    At<unsigned>(At<unsigned char*>(self, 0x4), offset + 0x4) = second;
    At<unsigned>(At<unsigned char*>(self, 0x4), offset + 0x8) = key;
    return at;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ae690, nfs::frontend::InsertSorted_5ae690);
NFS_DIAGNOSTIC_CODE(0x005ae690, nfs::frontend::InsertSorted_5ae690);
