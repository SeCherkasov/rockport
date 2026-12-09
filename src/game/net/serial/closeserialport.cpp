#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "game/memory/allocation/heap.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// CloseSerialPort, EA library unit 27.

namespace nfs::net {
namespace {

template <class T>
inline T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// The function an import slot holds. The original loads the slot and calls the
// register -- `mov edi,DWORD PTR ds:0x8900dc; call edi` -- rather than going
// through the six-byte thunk, and this does the same: the slot is read, not
// the thunk.
template <class Signature>
inline Signature* ImportAt(unsigned slot) {
    Signature* entry;
    __builtin_memcpy(&entry, reinterpret_cast<const void*>(slot),
                     sizeof entry);
    return entry;
}

}  // namespace

// 0x00857B80. Closes a serial port: stops the thread that is driving it, hands
// the port handle back to Windows, closes three more handles and frees three
// blocks.
//
// What the object is is not guessed. The four import slots the original calls
// through name it: 0x008900DC is KERNEL32's Sleep, 0x00890134 SetCommMask,
// 0x0089012C PurgeComm and 0x00890078 CloseHandle. A handle that SetCommMask
// and PurgeComm accept is a communications resource, so +0x80 is the port and
// the three at +0x94, +0xA8 and +0xBC are ordinary handles -- events, by the
// company they keep.
//
// The word at +0xD0 is a state another thread owns. The original writes it and
// then spins on it with Sleep(0) between reads, twice: first out of state 4
// through 6, then into state 1 through 9. Both reads are through `volatile`
// here for the reason the original re-reads memory -- nothing in this function
// can change that word, so a compiler that reads it once spins forever. Neither
// loop has a way out other than the other thread answering, and that is the
// original's design, not an oversight copied over.
//
// Every import is called with its arguments pushed and none taken back, which
// is what says stdcall, and stdcall is what Win32 is. The three frees go to
// 0x0078AF60 -- the jump into the general heap at 0x004655F0 -- and take their
// arguments back, which is what says those are cdecl.
void SerialTransport::Destroy(void* port) {
    const volatile int* const state =
        reinterpret_cast<const volatile int*>(
            static_cast<unsigned char*>(port) + 0xd0);

    auto* const sleep = ImportAt<void NFS_STDCALL(unsigned)>(NFS_IMPORT_AT(Sleep));

    if (*state == 4) {
        ::nfs::StoreWord(port, 0xd0, 6);
        do {
            sleep(0);
        } while (*state == 6);
    }

    ::nfs::StoreWord(port, 0xd0, 9);
    do {
        sleep(0);
    } while (*state != 1);

    auto* const closeHandle =
        ImportAt<int NFS_STDCALL(void*)>(NFS_IMPORT_AT(CloseHandle));

    void* const line = Read<void*>(port, 0x80);
    if (line != reinterpret_cast<void*>(~0u)) {
        ImportAt<int NFS_STDCALL(void*, unsigned)>(NFS_IMPORT_AT(SetCommMask))(line, 2);
        ImportAt<int NFS_STDCALL(void*, unsigned)>(NFS_IMPORT_AT(PurgeComm))(
            Read<void*>(port, 0x80), 0xf);
        closeHandle(Read<void*>(port, 0x80));
    }

    closeHandle(Read<void*>(port, 0x94));
    closeHandle(Read<void*>(port, 0xa8));
    closeHandle(Read<void*>(port, 0xbc));

    ::nfs::memory::HeapFree(Read<void*>(port, 0xe8));
    ::nfs::memory::HeapFree(Read<void*>(port, 0x104));
    ::nfs::memory::HeapFree(port);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857b80, nfs::net::SerialTransport::Destroy);
NFS_DIAGNOSTIC_CODE(0x00857b80, nfs::net::SerialTransport::Destroy);
