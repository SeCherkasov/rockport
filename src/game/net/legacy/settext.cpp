#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SetText, EA library unit 25.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00848560, 39 bytes. When the byte at +0x4E8 is set, copies the text
// (second word) into the 0x100-byte buffer at +0x1D4 with 0x0083A630
// (cdecl, three words, add esp,0xC). Neither caller (0x008378FE,
// 0x008379CF) reads eax. cdecl, `ret`.

void SetText_848560(void* self, const char* text) {
    if (At<unsigned char>(self, 0x4e8) == 0) {
        return;
    }
    ::nfs::str::bytes::CopyTerminated(
        static_cast<char*>(self) + 0x1d4, 0x100, text);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848560, nfs::net::SetText_848560);
NFS_DIAGNOSTIC_CODE(0x00848560, nfs::net::SetText_848560);
