#include "game/attrib/collections/ugroup_lookup_entries.h"
#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::attrib {
void* NFS_THISCALL LocateFirst_5ced30(void* self, unsigned key) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(key) : "memory");
    return static_cast<UGroup*>(self)->LocateFirstBorrowed(*incoming);
}
void* NFS_THISCALL LocateSecond_5cf0d0(void* self, unsigned key) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(key) : "memory");
    return static_cast<UGroup*>(self)->LocateSecondBorrowed(*incoming);
}
}

NFS_BIND_CODE(0x005ced30, nfs::attrib::LocateFirst_5ced30);
NFS_DIAGNOSTIC_CODE(0x005ced30, nfs::attrib::LocateFirst_5ced30);
NFS_BIND_CODE(0x005cf0d0, nfs::attrib::LocateSecond_5cf0d0);
NFS_DIAGNOSTIC_CODE(0x005cf0d0, nfs::attrib::LocateSecond_5cf0d0);

namespace nfs::attrib {
namespace {
unsigned SearchRecordRange(unsigned count, unsigned char** cursor, unsigned key) {
    auto& record = *reinterpret_cast<UGroupRecord* volatile*>(cursor);
    return UGroupRecordRange{nullptr, count}.LowerBound(record, key);
}
}
// Only the legacy address boundary uses EBX. Typed group consumers call the
// record-range owner directly and never round-trip through this ABI adapter.
NFS_TAKE_EBX_CDECL_R(2, unsigned, LowerBoundRecord_5c79a0,
    ([[maybe_unused]] unsigned char** cursor, [[maybe_unused]] unsigned key), SearchRecordRange)
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c79a0, nfs::attrib::LowerBoundRecord_5c79a0);
NFS_DIAGNOSTIC_CODE(0x005c79a0, nfs::attrib::LowerBoundRecord_5c79a0);

// Two register fronts for LowerBoundRecord_5c79a0 (attrib/recordsearch.cpp,
// belongs next to it): the key in eax and the cursor pointer in ecx go on
// the stack, and the count rides on in ebx, which the search reads
// unwritten.

namespace nfs::attrib {
namespace {

// 0x005C7A50 and 0x005C7A60, 11 bytes each, byte for byte the same:
// `push eax; push ecx; call 0x005C79A0; add esp,8; ret`, ebx untouched on
// the way. The address is the template parameter only so that each copy
// is its own body. No call site in the image.
template <unsigned Address>
unsigned LowerBoundBody(unsigned key, unsigned char** cursor,
                        unsigned count) {
    auto& record = *reinterpret_cast<UGroupRecord* volatile*>(cursor);
    return UGroupRecordRange{nullptr, count}.LowerBound(record, key);
}

}  // namespace

NFS_TAKE_EAX_ECX_EBX_CDECL_R(0, unsigned, LowerBound_5c7a50, (),
                             LowerBoundBody<0x005c7a50u>)
NFS_TAKE_EAX_ECX_EBX_CDECL_R(0, unsigned, LowerBound_5c7a60, (),
                             LowerBoundBody<0x005c7a60u>)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c7a50, nfs::attrib::LowerBound_5c7a50);
NFS_DIAGNOSTIC_CODE(0x005c7a50, nfs::attrib::LowerBound_5c7a50);
NFS_BIND_CODE(0x005c7a60, nfs::attrib::LowerBound_5c7a60);
NFS_DIAGNOSTIC_CODE(0x005c7a60, nfs::attrib::LowerBound_5c7a60);
