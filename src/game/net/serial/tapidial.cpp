#include "game/net/serial/tapi_api.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Dialling out on a TAPI line: lineMakeCall with a LINECALLPARAMS block
// built on the stack, next to net/tapiimports.cpp.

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

// 0x0084D4E0, 176 bytes. A 0x470-byte LINECALLPARAMS, zeroed by
// `rep stosd` (0x11C words), gets its total size 0x470 (+0x00), bearer
// mode 1 (+0x04), media mode 0x10 (+0x10), flags 2 (+0x14), address mode
// 1 (+0x18) and address ID 0 (+0x1C); the text from esi is copied to +0x70
// byte by byte, and its length (without the zero) and offset 0x70 go to
// +0x38 and +0x3C. lineMakeCall is then called with the line, the call
// handle's address, that copy as the destination, the country and the
// block, and its answer returned. /GS frame: cookie 0x00906980, check
// 0x007D6CB0. cdecl, three words, bare `ret`; the text taken in esi
// (`mov eax,esi` at 0x0084D53F); both calls in 0x0084D590 load esi first
// and read the answer (`test eax,eax` at 0x0084D67C and 0x0084D7B5).
long TapiSession::PlaceCallIncoming(const volatile unsigned* cells, const char* number) {
    const unsigned cookie = runtime::StackCookie::Capture();
    alignas(8) unsigned char params[0x470];
    ::nfs::ZeroWordsBlock(params, 0x11cu);
    At<unsigned>(params, 0x04) = 1;
    At<unsigned>(params, 0x18) = 1;
    At<unsigned>(params, 0x00) = 0x470;
    At<unsigned>(params, 0x10) = 0x10;
    At<unsigned>(params, 0x14) = 2;
    At<unsigned>(params, 0x1c) = 0;
    At<unsigned>(params, 0x3c) = 0x70;
    char* const text = reinterpret_cast<char*>(params + 0x70);
    ::nfs::CopyText(text, number);
    const unsigned length = ::nfs::TextLength(text);
    const unsigned country = cells[2];
    At<unsigned>(params, 0x38) = length;
    unsigned* const call = reinterpret_cast<unsigned*>(cells[1]);
    const unsigned line = cells[0];
    const long answer = TapiApi::MakeCall(
        line, call, text, country, params);
    runtime::StackCookie::Check(cookie);
    return answer;
}

long TapiSession::PlaceCall(const char* number, unsigned line, unsigned* call,
                            unsigned country) {
    const unsigned cells[] = {line, reinterpret_cast<unsigned>(call), country};
    return PlaceCallIncoming(cells, number);
}

NFS_TAKES_ESI_CDECL __attribute__((naked)) long TapiSession::PlaceCallEntry(
        unsigned, unsigned*, unsigned) {
    __asm__ volatile("lea 4(%%esp), %%edx\n\tpush %%esi\n\tpush %%edx\n\t"
                     "call %c0\n\tlea 8(%%esp), %%esp\n\tret"
                     :: "i"(&TapiSession::PlaceCallIncoming));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084d4e0, nfs::net::TapiSession::PlaceCallEntry);
NFS_DIAGNOSTIC_CODE(0x0084d4e0, nfs::net::TapiSession::PlaceCallEntry);
