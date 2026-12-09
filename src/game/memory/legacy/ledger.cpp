#include "game/thread/system_mutex.h"
#include "game/audio/original_data/split_record_addresses.h"
#include "game/hash/crc32.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/memory/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::string {
int bMatchNameWithWildcard(const char* pattern, const char* text);
}  // namespace nfs::string



// The leaves of the allocation ledger that sits in the 0x0064B0E0..0x0064CEB0
// run: the tables that hold one record per allocation category, the two ways
// of finding a record -- by key, and by walking a path of names -- the one
// that adds a record at a path, and the heap sample that fills a record in.
//
// Four more come with them because they serve the same records and nothing
// else: the CRC over a record's span, the "%d %s(%d)" line a record is
// described by, the wildcard the category filter is matched against, and the
// critical section a ledger brings up four bytes into itself.
//
// They shared a file with the region table, the curves and the outer loop only
// because MSVC gave those the same stretch of the image.


namespace nfs::memory {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0064CC80. The CRC of the span at +0x08, of the length at +0x14, seeded
// with all ones.
unsigned NFS_THISCALL Checksum_64cc80(void* self) {
    return hash::Crc32::Calculate(
        At<const void*>(self, 0x8), At<int>(self, 0x14), 0xffffffffu);
}

// 0x0064CD20. "%d %s(%d)" of a counter and two of the object's fields, into
// the one shared buffer at 0x00925EF8, which is also the answer.
const char* NFS_THISCALL Describe_64cd20(void* self) {
    char* const buffer = &NFS_OBJ(bss_00925EF8, .text[0]);
    str::Format(buffer, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8A04)),
                Global<int>(NFS_AT(bss_00925968)), At<const char*>(self, 0xc),
                At<int>(self, 0x3c));
    return buffer;
}

// 0x0064CB70. Whether the name matches the wildcard at 0x008A89E8; the pattern
// goes first and the answer is inverted, so a matcher's non-zero is a false
// here. Only al is written.
bool MatchPattern_64cb70(const char* text) {
    return ::nfs::Named<int(const char*, const char*)>(&::nfs::string::bMatchNameWithWildcard)(
               reinterpret_cast<const char*>(NFS_AT_INT(copSpeechArchivePattern)), text) == 0;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0064CEB0. Bring up the critical section four bytes into this. The original
// sets no ecx of its own, so the this it hands on is the caller's; declaring
// the function thiscall passes exactly that through.
bool NFS_THISCALL InitLock_64ceb0(void* self) {
    ::nfs::thread::SystemMutex::Initialize(self);
    return true;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0064cb70, nfs::memory::MatchPattern_64cb70);
NFS_DIAGNOSTIC_CODE(0x0064cb70, nfs::memory::MatchPattern_64cb70);
NFS_BIND_CODE(0x0064cc80, nfs::memory::Checksum_64cc80);
NFS_DIAGNOSTIC_CODE(0x0064cc80, nfs::memory::Checksum_64cc80);
NFS_BIND_CODE(0x0064cd20, nfs::memory::Describe_64cd20);
NFS_DIAGNOSTIC_CODE(0x0064cd20, nfs::memory::Describe_64cd20);
NFS_BIND_CODE(0x0064ceb0, nfs::memory::InitLock_64ceb0);
NFS_DIAGNOSTIC_CODE(0x0064ceb0, nfs::memory::InitLock_64ceb0);
