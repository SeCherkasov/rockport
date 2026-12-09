#include "game/string/string.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend


// PublishLocal, EA library unit 00.

namespace nfs::net {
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

// The 0x70-byte stats record, passed by value.
struct Record7914b0 {
    unsigned word[0x1C];
};
static_assert(sizeof(Record7914b0) == 0x70, "the record is 0x70 bytes");

// 0x0083FAF0 -- address text, cdecl, one word; 0x00460C70 -- bStrCpy,
// cdecl; 0x0078C730 -- stats singleton, cdecl; 0x0078CEA0 -- publish a
// record line, thiscall `ret 0x74` (the record by value, then a word).
using Get7914b0Fn = void*();
using Publish7914b0Fn = int NFS_THISCALL(void* self, Record7914b0 record,
                                         int flag);

// 0x007914B0, 72 bytes. Clears the 0x70-byte record in place (0x1C
// dwords), copies the text of the address [0x009B417C] into its head,
// sets +0x70 to 1 -- the word just past it, which the original writes --
// and publishes a copy of the record with 1 to the stats singleton.
// Thiscall, `ret`.
void NFS_THISCALL PublishLocal_7914b0(void* self) {
    ::nfs::FillWords(self, 0, 0x1C);
    ::nfs::str::Copy(
        static_cast<char*>(self),
        IPv4SocketAddress::FormatHostWord(
            NFS_OBJ(bss_009B417C)));
    At<unsigned>(self, 0x70) = 1;
    Record7914b0 copy;
    ::nfs::CopyWords(&copy, self, 0x1C);
    void* const stats = ::nfs::Named<Get7914b0Fn>(&::nfs::frontend::SingletonAt9b4c08)();
    ::nfs::CodeAt<Publish7914b0Fn>(0x0078cea0u)(stats, copy, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007914b0, nfs::net::PublishLocal_7914b0);
NFS_DIAGNOSTIC_CODE(0x007914b0, nfs::net::PublishLocal_7914b0);
