#include "game/string/escaped_fields.h"
#include "core/hook.h"
#include "core/original.h"

// Two leaves of the lobby request code, unassigned_24.obj: dropping a
// request context's reply text (the context net/startrequest.cpp and
// net/offerrequest.cpp clear the same way: the text behind +0x0, its
// length at +0x1210), and reading one comma-separated field through
// ExtractField, which net/rowtable.cpp, net/playerline.cpp and
// net/readrooms.cpp call too. Neither has a caller in the image.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00842920, 20 bytes. Writes a nought byte at the start of the reply
// text the context points to and clears the length at +0x1210. cdecl, one
// word, bare `ret`.
void DropReply_842920(void* context) {
    *At<char*>(context, 0x0) = 0;
    At<int>(context, 0x1210) = 0;
}

// 0x00842CC0, 33 bytes. Field `index` of the comma-separated text, into
// the destination of the given capacity, with no fallback; the first
// argument is not read. The answer is ExtractField's. cdecl, five words,
// bare `ret`.
int CommaField_842cc0(void* /*unused*/, char* destination, int capacity,
                      const char* text, int index) {
    return str::EscapedFields(text, ',').Read(index, destination, capacity);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842920, nfs::net::DropReply_842920);
NFS_DIAGNOSTIC_CODE(0x00842920, nfs::net::DropReply_842920);
NFS_BIND_CODE(0x00842cc0, nfs::net::CommaField_842cc0);
NFS_DIAGNOSTIC_CODE(0x00842cc0, nfs::net::CommaField_842cc0);
