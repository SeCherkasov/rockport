#include "game/net/serial/tapi_api.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Opening a TAPI line, with a native entry preserving the borrowed caller cells.

namespace nfs::net {

// 0x0084D3E0, 81 bytes. The device in esi and the application handle in
// edi, then four cdecl words (the line out, the callback instance, the
// privileges and the media modes), bare `ret`. Negotiates the version
// between 0x10004 and 0x20002 into a word (cleared first) and a 16-byte
// extension id; a nonzero answer is returned, otherwise lineOpen's with
// that version, extension version 0 and no call parameters.
long TapiSession::OpenLineIncoming(const volatile unsigned* cells, unsigned device,
                                    unsigned application) {
    unsigned version;
    unsigned extension[4];
    version = 0;
    const long refused = TapiApi::NegotiateVersion(
        application, device, 0x10004u, 0x20002u, &version, extension);
    if (refused != 0) {
        return refused;
    }
    const unsigned media = cells[3];
    const unsigned instance = cells[1];
    const unsigned privileges = cells[2];
    unsigned* const line = reinterpret_cast<unsigned*>(cells[0]);
    return TapiApi::Open(application, device, line, version, 0u, instance,
                         privileges, media, nullptr);
}


long TapiSession::OpenLine(unsigned device, unsigned application, unsigned* line,
                           void* instance, int privileges, int media) {
    const unsigned cells[] = {reinterpret_cast<unsigned>(line),
        reinterpret_cast<unsigned>(instance), static_cast<unsigned>(privileges),
        static_cast<unsigned>(media)};
    return OpenLineIncoming(cells, device, application);
}

NFS_TAKES_ESI_EDI_CDECL __attribute__((naked)) long TapiSession::OpenLineEntry(
        unsigned*, void*, int, int) {
    __asm__ volatile("lea 4(%%esp), %%edx\n\tpush %%edi\n\tpush %%esi\n\t"
                     "push %%edx\n\tcall %c0\n\tlea 12(%%esp), %%esp\n\tret"
                     :: "i"(&TapiSession::OpenLineIncoming));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084d3e0, nfs::net::TapiSession::OpenLineEntry);
NFS_DIAGNOSTIC_CODE(0x0084d3e0, nfs::net::TapiSession::OpenLineEntry);
