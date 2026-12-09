#include "game/time/clock.h"
#include "platform/imports.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "game/memory/allocation/network_heap.h"
#include "core/original.h"
#include "core/field.h"
#include "game/net/original_data/objects.h"

// The serial transport's constructor. It stands next to the UDP one in
// sweeptimersslot.cpp and is built to the same plan, and the object it makes is the
// one SerialTransport::Destroy takes apart again.

namespace nfs::net {
namespace {

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

// The zero fill the original writes as `rep stosl`. It has to stay that
// instruction: at -O3 a written-out loop becomes a call to memset, and the original makes
// no call there.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

template <class Signature>
inline Signature* ImportAt(unsigned slot) {
    Signature* entry;
    __builtin_memcpy(&entry, reinterpret_cast<const void*>(slot), sizeof entry);
    return entry;
}

}  // namespace

// 0x00858540. Makes a serial transport: 0x1948 bytes from 0x0078AF30, cleared
// with `rep stosl` over 0x652 words -- again the whole block and not a prefix --
// then filled in, given a thread, and answered.
//
// The first fourteen words are the object's own dispatch table written into the
// object, the same shape as the UDP transport's. Slot 0 is 0x00858540, this
// function; slot 1 is SerialTransport::Destroy. The entries point directly
// to their named owners while retaining the original flat table layout.
//
// The seven bytes at +0x4C are "SERIAL" and its terminator, copied from
// 0x008C769C as a word, a half and a byte, exactly as the original copies them.
//
// The buffers follow the same arithmetic as the UDP side but with a different
// margin: the datagram size gains 0x10 rather than being rounded to a multiple
// of four, and that figure -- at +0xD8 and again at +0xF0 -- times each of the
// two counts gives the two allocations at +0xE8 and +0x104, with the byte
// totals at +0xDC and +0xF4 beside them. Neither allocation is checked.
//
// Six imports are reached through their slots rather than by name, because that
// is what the original does and the slot is the only thing that is certainly
// right: InitializeCriticalSection at 0x00890260 for the section at +0x1924,
// GetCurrentThreadId at 0x00890204 for +0xCC, CreateEventA at 0x00890194 three
// times for +0x94, +0xA8 and +0xBC -- each a manual-reset event that starts
// signalled -- CreateThread at 0x0089015C, SetThreadPriority at 0x008900D4 and
// CloseHandle at 0x00890078.
//
// The thread runs 0x00857810 on this object. A failed CreateThread answers zero
// and leaves the whole block, its two buffers, its section and its three events
// behind; that is what the original does and it is reproduced rather than
// tidied. A successful one raises the thread's priority to 2, drops the handle
// -- the thread is never waited for through it -- and answers the object.
void* SerialTransport::Create(unsigned datagram, unsigned receiveCount,
                                 unsigned sendCount) {
    unsigned char* const self =
        static_cast<unsigned char*>(::nfs::memory::AllocateNetworkBlock(0x1948u));
    if (self == nullptr) {
        return nullptr;
    }

    ZeroWords(self, 0x652u);

    ::nfs::StoreWord(self, 0x00, reinterpret_cast<unsigned>(&SerialTransport::Create));
    ::nfs::StoreWord(self, 0x04, reinterpret_cast<unsigned>(&SerialTransport::Destroy));
    ::nfs::StoreWord(self, 0x08, reinterpret_cast<unsigned>(&SerialTransport::ListPorts));
    ::nfs::StoreWord(self, 0x0c, reinterpret_cast<unsigned>(&SerialTransport::UnusedOperation));
    ::nfs::StoreWord(self, 0x10, reinterpret_cast<unsigned>(&SerialTransport::Listen));
    ::nfs::StoreWord(self, 0x14, reinterpret_cast<unsigned>(&SerialTransport::Stop));
    ::nfs::StoreWord(self, 0x18, reinterpret_cast<unsigned>(&SerialTransport::Connect));
    ::nfs::StoreWord(self, 0x1c, reinterpret_cast<unsigned>(&SerialTransport::Disconnect));
    ::nfs::StoreWord(self, 0x20, reinterpret_cast<unsigned>(&SerialTransport::UnusedInfo));
    ::nfs::StoreWord(self, 0x24, reinterpret_cast<unsigned>(&SerialTransport::State));
    ::nfs::StoreWord(self, 0x28, reinterpret_cast<unsigned>(&::nfs::time::TickCount));
    ::nfs::StoreWord(self, 0x2c, reinterpret_cast<unsigned>(&SerialTransport::Send));
    ::nfs::StoreWord(self, 0x30, reinterpret_cast<unsigned>(&SerialTransport::Peek));
    ::nfs::StoreWord(self, 0x34, reinterpret_cast<unsigned>(&SerialTransport::Receive));

    ::nfs::StoreWord(self, 0x4c, ReadAt<unsigned>(NFS_AT(rdata_008C769C)));
    __builtin_memcpy(self + 0x50, reinterpret_cast<const void*>(NFS_AT(rdata_008C769C, 0x4)), 2);
    self[0x52] = ReadAt<unsigned char>(NFS_AT(rdata_008C769C, 0x6));

    ImportAt<void NFS_STDCALL(void*)>(NFS_IMPORT_AT(InitializeCriticalSection))(self + 0x1924);

    const unsigned span = datagram + 0x10u;
    const unsigned receiveBytes = span * receiveCount;
    ::nfs::StoreWord(self, 0xd8, span);
    ::nfs::StoreWord(self, 0xdc, receiveBytes);
    ::nfs::StoreWord(self, 0xe8,
                     reinterpret_cast<unsigned>(::nfs::memory::AllocateNetworkBlock(receiveBytes)));

    const unsigned sendBytes = span * sendCount;
    ::nfs::StoreWord(self, 0xf0, span);
    ::nfs::StoreWord(self, 0xf4, sendBytes);
    ::nfs::StoreWord(
        self, 0x104,
        reinterpret_cast<unsigned>(::nfs::memory::AllocateNetworkBlock(sendBytes)));

    ::nfs::StoreWord(self, 0x90c, 0u);
    ::nfs::StoreWord(self, 0x1918, 0u);
    ::nfs::StoreWord(self, 0x1914, 0u);
    ::nfs::StoreWord(self, 0x1910, 0x800u);
    ::nfs::StoreWord(self, 0xd0, 1u);
    ::nfs::StoreWord(self, 0xd4, 0u);

    ::nfs::StoreWord(self, 0xcc,
                     ImportAt<unsigned NFS_STDCALL()>(NFS_IMPORT_AT(GetCurrentThreadId))());
    ::nfs::StoreWord(self, 0x80, 0xffffffffu);

    using CreateEventFn = unsigned NFS_STDCALL(void*, int, int, const char*);
    CreateEventFn* const createEvent = ImportAt<CreateEventFn>(NFS_IMPORT_AT(CreateEventA));
    ::nfs::StoreWord(self, 0x94, createEvent(nullptr, 1, 1, nullptr));
    ::nfs::StoreWord(self, 0xa8, createEvent(nullptr, 1, 1, nullptr));
    ::nfs::StoreWord(self, 0xbc, createEvent(nullptr, 1, 1, nullptr));

    unsigned threadId = 0;
    using CreateThreadFn =
        unsigned NFS_STDCALL(void*, unsigned, unsigned, void*, unsigned,
                             unsigned*);
    const unsigned thread = ImportAt<CreateThreadFn>(NFS_IMPORT_AT(CreateThread))(
        nullptr, 0, reinterpret_cast<unsigned>(&SerialTransport::Run), self, 0, &threadId);
    if (thread == 0) {
        return nullptr;
    }

    ImportAt<int NFS_STDCALL(unsigned, int)>(NFS_IMPORT_AT(SetThreadPriority))(thread, 2);
    ImportAt<int NFS_STDCALL(unsigned)>(NFS_IMPORT_AT(CloseHandle))(thread);
    return self;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858540, nfs::net::SerialTransport::Create);
NFS_DIAGNOSTIC_CODE(0x00858540, nfs::net::SerialTransport::Create);
