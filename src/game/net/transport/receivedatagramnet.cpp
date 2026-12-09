#include "core/field.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep50 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using RecvFromFn = int NFS_STDCALL(int, void*, int, int, void*, int*);
using LastErrorFn = int NFS_STDCALL();

}  // namespace

// 0x00866BC0. Receive one datagram. The sender's address and port are handed
// back through `peer` in the same two fields 0x00866B50 reads, still in
// network order. An error is folded into a length of zero after
// WSAGetLastError has been asked -- the original asks and throws the answer
// away, which is how a non-blocking socket's WSAEWOULDBLOCK is swallowed.
int ReceiveDatagram_866bc0(void* endpoint, void* peer, void* payload,
                           int capacity) {
    int address_length = 0x10;
    if (endpoint == nullptr) {
        return 0;
    }

    unsigned char source[16];
    At<int>(source, 0x00) = 0;
    At<int>(source, 0x04) = 0;
    At<int>(source, 0x08) = 0;
    At<int>(source, 0x0c) = 0;

    int received = Global<RecvFromFn*>(NFS_IMPORT_AT(recvfrom))(
        At<int>(endpoint, 0x00), payload, capacity, 0, source, &address_length);
    if (received == -1) {
        Global<LastErrorFn*>(NFS_IMPORT_AT(WSAGetLastError))();
        received = 0;
    }

    At<unsigned>(peer, 0x00) = At<unsigned>(source, 0x04);
    At<unsigned>(peer, 0x04) = At<unsigned short>(source, 0x02);
    return received;
}

}  // namespace nfs::sweep50

NFS_BIND_CODE(0x00866bc0, nfs::sweep50::ReceiveDatagram_866bc0);
NFS_DIAGNOSTIC_CODE(0x00866bc0, nfs::sweep50::ReceiveDatagram_866bc0);
