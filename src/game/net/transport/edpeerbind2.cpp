#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The last step of the peer bind in net/edpeerbind.cpp (0x00851550 calls
// it through its own register thunk): the driver takes the bound socket.
// Belongs next to net/edpeerbind.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x0084FCC0 -- the driver in esi (`mov [esi+0xC8],eax` first, never
// written), nothing on the stack, bare `ret`, no answer read: resets the
// window words and stamps two clocks.
NFS_PASS_ESI_CDECL_R(0, void, ResetWindows_84fcc0,
                     ([[maybe_unused]] void* driver), 0x0084fcc0u)

namespace {

// 0x00851080, 121 bytes. The driver in eax (`mov esi,eax` first), the
// socket record in ebx, the sixteen-byte address in edi; nothing on the
// stack, bare `ret`. A driver whose state (+0x94) is not 1 closes the
// record (0x0084AF40) and answers -2. Otherwise +0x80 and +0x48 are
// cleared, the windows reset (0x0084FCC0), the address is copied to
// +0x84, the record goes to +0x80 and +0x48, the record is started
// (0x0084B560 with 2, 100, 0 and the handler 0x00850CE0), the state
// becomes 2 and the answer is 0.
int OpenBound_851080Body(unsigned char* driver, void* record,
                         const unsigned* address) {
    if (At<int>(driver, 0x94) != 1) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(record));
        return -2;
    }
    At<void*>(driver, 0x80) = nullptr;
    At<void*>(driver, 0x48) = nullptr;
    ResetWindows_84fcc0(driver);
    unsigned* const copy = &At<unsigned>(driver, 0x84);
    copy[0] = address[0];
    copy[1] = address[1];
    copy[2] = address[2];
    copy[3] = address[3];
    At<void*>(driver, 0x80) = record;
    At<void*>(driver, 0x48) = record;
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(record), 2u, 0x64u, nullptr,
        CodeAddress<NfsCodePtr>(0x00850ce0u));
    At<int>(driver, 0x94) = 2;
    return 0;
}

}  // namespace

NFS_TAKE_EAX_EBX_EDI_CDECL_R(0, int, OpenBound_851080, (),
                             OpenBound_851080Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00851080, nfs::net::OpenBound_851080);
NFS_DIAGNOSTIC_CODE(0x00851080, nfs::net::OpenBound_851080);
