#include "game/net/transport/transport_certificate.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::net {

// Native858D10: DER tag/length algorithm; borrowed range and optional outputs.
const unsigned char* TransportCertificate::ReadDerHeader(const unsigned char* cursor,
                                           const unsigned char* end,
                                           unsigned* tag, unsigned* length) {
    if (length != nullptr)
        *length = 0;
    if (tag != nullptr)
        *tag = 0;
    if (cursor == nullptr || cursor == end)
        return nullptr;
    if (tag != nullptr)
        *tag = *cursor;
    ++cursor;
    if (cursor == end)
        return nullptr;
    unsigned value = *cursor++;
    if (value > 0x7fu) {
        int count = static_cast<int>(value & 0x7fu);
        value = 0;
        while (count > 0) {
            if (cursor == end)
                return nullptr;
            value = (value << 8) | *cursor++;
            --count;
        }
    }
    if (length != nullptr)
        *length = value;
    return cursor;
}

// Preserve the exact native four-register boundary for existing bindings.
NFS_TAKE_EAX_EDI_ECX_ESI_CDECL_R(0, const unsigned char*, TransportCertificate::ReadHeaderNative,
    ([[maybe_unused]] const unsigned char* at, [[maybe_unused]] const unsigned char* end,
     [[maybe_unused]] unsigned* tag, [[maybe_unused]] unsigned* length),
    TransportCertificate::ReadDerHeader)

// Native858DD0: bounded byte copy and count-not-copied reply.
int NFS_REGPARM3 TransportCertificate::CopyField(int count, int room, char* destination,
                                  const char* source) {
    if (count > 0 && room > 1) {
        const int copied = count < room - 1 ? count : room - 1;
        ::nfs::CopyBytes(destination, source, static_cast<unsigned>(copied));
        destination += copied;
        count -= copied;
        room -= copied;
    }
    if (room > 0) {
        *destination = 0;
    }
    return count;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858d10, nfs::net::TransportCertificate::ReadHeaderNative);
NFS_DIAGNOSTIC_CODE(0x00858d10, nfs::net::TransportCertificate::ReadHeaderNative);
NFS_BIND_CODE(0x00858dd0, nfs::net::TransportCertificate::CopyField);
NFS_DIAGNOSTIC_CODE(0x00858dd0, nfs::net::TransportCertificate::CopyField);
