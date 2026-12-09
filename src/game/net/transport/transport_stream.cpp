#include "game/net/transport/transport_record_reader.h"
#include "game/net/transport/transport_stream.h"
#include "game/net/transport/transport_record_writer.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"

namespace nfs::net {

// The returned view belongs to the connection buffer. Its algorithm is unchanged.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The native forward DWORD run and BYTE tail also define overlap behavior.
void MoveBytes(void* destination, const void* source, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(tail)
                     :
                     : "memory");
}

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
unsigned Length(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
        __asm__("" : "+r"(cursor));
    }
    return static_cast<unsigned>(cursor - text);
}

}  // namespace

// 0x0085A550 -- write a body out. A negative length means the body is text and
// its length is taken from it; either way it is clamped to 0x3E80. Kind 0x10
// is the buffered path and answers with the number of bytes taken, kind 0x14
// hands the work to the socket and answers with whatever it says.
int TransportStream::Write(void* self, const char* body, int length) {
    void* const buffer = At<void*>(self, 0x120);
    int answer = -1;
    if (length < 0) { length = static_cast<int>(Length(body)); }
    if (length > 0x3e80) { length = 0x3e80; }

    if (At<unsigned>(self, 0x118) == 0x10) {
        answer = 0;
        if (At<unsigned>(buffer, 0x4) == 0) {
            if (::nfs::net::TransportRecordWriter::Append(
                    self, body, length) >= 0) {
                answer = length;
            }
        }
    }
    if (At<unsigned>(self, 0x118) == 0x14) {
        // SocketRecordPrefix::SendPacket keeps the six cdecl words. The last
        // two arguments are a destination address and its length; the original
        // passes zero for both on this path, and so do we.
        answer = ::nfs::net::SocketRecordPrefix::SendPacket(
            reinterpret_cast<::nfs::net::SocketRecordPrefix*>(At<void*>(self, 0x0)), body, length, 0, 0, 0);
    }
    return answer;
}

// 0x0085A5D0 -- read a body in. On the buffered path the pending block is
// filled once the writer and the reader agree on a length above four; what is
// handed back is a slice of it, and the block is dropped when the reader has
// caught up. A short answer is terminated, a full one is not.
int TransportStream::Read(void* self, char* out, int length) {
    void* const buffer = At<void*>(self, 0x120);
    int answer = -1;

    if (At<unsigned>(self, 0x118) == 0x10) {
        answer = 0;
        if (At<void*>(buffer, 0x801c) == nullptr) {
            const int filled = At<int>(buffer, 0x4010);
            if (At<int>(buffer, 0x400c) == filled) {
                if (filled > 4) {
                    At<int>(buffer, 0x4014) = 0;
                    At<void*>(buffer, 0x801c) =
                        TransportRecordReader::Verify(self);
                } else if (At<unsigned>(self, 0x11c) != 0) {
                    answer = -1;
                }
            }
        }

        char* const block = static_cast<char*>(At<void*>(buffer, 0x801c));
        if (block != nullptr) {
            int taken = At<int>(buffer, 0x4010) - At<int>(buffer, 0x4014);
            if (length < taken) { taken = length; }
            MoveBytes(out, block + At<int>(buffer, 0x4014),
                      static_cast<unsigned>(taken));
            const int reached = At<int>(buffer, 0x4014) + taken;
            const int total = At<int>(buffer, 0x4010);
            At<int>(buffer, 0x4014) = reached;
            answer = taken;
            if (reached >= total) {
                At<int>(buffer, 0x4010) = 0;
                At<int>(buffer, 0x400c) = 0;
                At<void*>(buffer, 0x801c) = nullptr;
            }
        }
    }

    if (At<unsigned>(self, 0x118) == 0x14) {
        // SocketRecordPrefix::ReceiveDatagram keeps the six cdecl words. The
        // last two arguments are a sender address and its length; the original
        // passes zero for both here, and so do we.
        answer = ::nfs::net::SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<::nfs::net::SocketRecordPrefix*>(At<void*>(self, 0x0)), out, length, 0, 0, 0);
    }

    if (answer > 0 && answer < length) { out[answer] = '\0'; }
    return answer;
}

// 0x0085A6F0 -- hand a question to the socket. Only the one whose tag reads
// 'stat' is answered again here: a kind of 0x1000 or more has no state to
// speak of, kind one is settled, and anything the socket did not answer with
// a positive number is passed on as it stands.
int TransportStream::Query(void* self, unsigned key, void* body, int room) {
    void* const socket = At<void*>(self, 0x0);
    if (socket == nullptr) { return -1; }

    int answer = ::nfs::net::SocketRecordPrefix::Query(
        static_cast<::nfs::net::SocketRecordPrefix*>(socket), key, body,
        room);
    if (key != 0x73746174u) { return answer; }

    const int kind = At<int>(self, 0x118);
    if (kind >= 0x1000) { answer = -1; }
    if (kind != 1) {
        if (answer <= 0) { return answer; }
        if (kind == 0x14 || kind == 0x10) { return answer; }
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085a550, nfs::net::TransportStream::Write);
NFS_DIAGNOSTIC_CODE(0x0085a550, nfs::net::TransportStream::Write);
NFS_BIND_CODE(0x0085a5d0, nfs::net::TransportStream::Read);
NFS_DIAGNOSTIC_CODE(0x0085a5d0, nfs::net::TransportStream::Read);
NFS_BIND_CODE(0x0085a6f0, nfs::net::TransportStream::Query);
NFS_DIAGNOSTIC_CODE(0x0085a6f0, nfs::net::TransportStream::Query);
