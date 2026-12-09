#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/transport/transport_certificate.h"
#include "game/string/small_decimal_text.h"
#include "game/net/transport/transport_record_reader.h"
#include "game/net/transport/transport_stream.h"
#include "game/net/transport/transport_record_writer.h"
#include "game/net/transport/network_public_key_state.h"
#include "game/net/transport/network_md5_state.h"
#include "game/net/transport/stream_cipher_state.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::net {
}  // namespace nfs::net


// Pump, EA library unit 27.

// Handshake pump of a secure session (unassigned_27).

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

// 0x0084B110 / 0x0084B1E0 -- cdecl (socket, data, length, 0, 0, 0): send
// and receive; the answer is the byte count, negative on failure.
// 0x0084B000 -- cdecl (socket, data, length).
using Write859e60Fn = int (void* socket, void* data, int length);
// 0x0084B350 -- cdecl (socket, tag, 0, 0): positive when ready, negative
// on failure.
// 0x00858AB0 -- cdecl (session): the received record's body.
// 0x00858E00 -- cdecl (session, destination, data, length); negative on
// failure.
// 0x008586F0 -- cdecl (out, bytes, generator): random bytes.
// 0x0085AD50 -- cdecl (key, data, length, 1): sets up a cipher key.
using Schedule859e60Fn = void(void* key, const void* data, int length,
                              int one);

// A whole record has arrived: header count equals the body count and it is
// longer than the header.
bool RecordArrived859e60(void* buffer) {
    const int expected = At<int>(buffer, 0x4010);
    return At<int>(buffer, 0x400c) == expected && expected > 4;
}

}  // namespace

// 0x00859E60, 1761 bytes. One step of the session's handshake. While the
// socket is open and the state lies in 0xA..0x10 it flushes the pending
// output (0x0084B110) and reads a record: the four-byte header, whose first
// two bytes (big-endian) give the body length -- below 0x8000 the length is
// `& 0x3FFF` plus the pad byte plus 3, otherwise `& 0x7FFF` plus 2 -- then
// the body (0x0084B1E0); a failed read raises +0x11C. The states then run in
// order, each able to hand over to the next in the same call: 1 polls the
// resolver at +0x4 (flat table, slot +0x8), taking 0x1001 on an empty
// address or 2 with the address stored big-endian at +0x10C, and releases it
// (slot +0xC); 2 connects; 3 waits for 'stat' and goes to 0xA (0x14 without
// a buffer) or 0x1002; 0xA sends CLIENT-HELLO; 0xB reads SERVER-HELLO and
// the certificate (0x1003 on failure); 0xC builds the master key, sends it
// encrypted with the server key and goes to 0xD; 0xD waits for the next
// record; 0xE derives both keys and sends CLIENT-FINISHED; 0xF waits for the
// server's answer and ends in 0x10. The /GS cookie is dropped. cdecl, bare
// `ret`.
void TransportStream::Service(void* session) {
    void* const buffer = At<void*>(session, 0x120);
    alignas(8) unsigned char context[0x60];
    alignas(8) unsigned char record[0x400];
    alignas(8) unsigned char keyState[0x51c];

    if (At<void*>(session, 0x0) != nullptr &&
        At<int>(session, 0x118) >= 0xa && At<int>(session, 0x118) <= 0x10) {
        const int sent = At<int>(buffer, 0x0);
        const int queued = At<int>(buffer, 0x4);
        if (sent < queued) {
            const int written = SocketRecordPrefix::SendPacket(
                reinterpret_cast<SocketRecordPrefix*>(At<void*>(session, 0x0)),
                static_cast<unsigned char*>(buffer) + 0x8 + sent,
                queued - sent, 0, 0, 0);
            if (written > 0) {
                At<int>(buffer, 0x0) += written;
            }
            if (At<int>(buffer, 0x0) == At<int>(buffer, 0x4)) {
                At<int>(buffer, 0x4) = 0;
                At<int>(buffer, 0x0) = 0;
            }
        }

        const int header = At<int>(buffer, 0x4010);
        if (header < 4) {
            const int got = SocketRecordPrefix::ReceiveDatagram(
                reinterpret_cast<SocketRecordPrefix*>(At<void*>(session, 0x0)),
                static_cast<unsigned char*>(buffer) + 0x4018 + header,
                4 - header, 0, 0, 0);
            if (got > 0) {
                const int total = At<int>(buffer, 0x4010) + got;
                At<int>(buffer, 0x4010) = total;
                At<int>(buffer, 0x400c) = total;
            } else if (got < 0) {
                At<int>(session, 0x11c) = 1;
            }
        }

        if (At<int>(buffer, 0x4010) == 4) {
            const int word = (At<unsigned char>(buffer, 0x4018) << 8) |
                             At<unsigned char>(buffer, 0x4019);
            At<int>(buffer, 0x4010) = word;
            if (word < 0x8000) {
                At<int>(buffer, 0x4010) =
                    At<unsigned char>(buffer, 0x401a) + (word & 0x3fff) + 3;
            } else {
                At<int>(buffer, 0x4010) = (word & 0x7fff) + 2;
            }
        }

        const int have = At<int>(buffer, 0x400c);
        const int want = At<int>(buffer, 0x4010);
        if (have < want) {
            const int got = SocketRecordPrefix::ReceiveDatagram(
                reinterpret_cast<SocketRecordPrefix*>(At<void*>(session, 0x0)),
                static_cast<unsigned char*>(buffer) + 0x4018 + have,
                want - have, 0, 0, 0);
            if (got > 0) {
                At<int>(buffer, 0x400c) += got;
            } else if (got < 0) {
                At<int>(session, 0x11c) = 1;
            }
        }
    }

    if (At<int>(session, 0x118) == 1) {
        void* const resolver = At<void*>(session, 0x4);
        using Poll859e60Fn = int(void* resolver);
        if (At<Poll859e60Fn*>(resolver, 0x8)(resolver) != 0) {
            void* const done = At<void*>(session, 0x4);
            if (At<unsigned>(done, 0x4) == 0u) {
                At<int>(session, 0x118) = 0x1001;
            } else {
                At<int>(session, 0x118) = 2;
                const unsigned address = At<unsigned>(done, 0x4);
                At<unsigned char>(session, 0x10f) =
                    static_cast<unsigned char>(address);
                At<unsigned char>(session, 0x10e) =
                    static_cast<unsigned char>(address >> 8);
                At<unsigned char>(session, 0x10d) =
                    static_cast<unsigned char>(address >> 16);
                At<unsigned char>(session, 0x10c) =
                    static_cast<unsigned char>(address >> 24);
            }
            using Release859e60Fn = void(void* resolver);
            At<Release859e60Fn*>(done, 0xc)(done);
            At<void*>(session, 0x4) = nullptr;
        }
    }

    if (At<int>(session, 0x118) == 2) {
        SocketRecordPrefix::Connect(reinterpret_cast<SocketRecordPrefix*>(
            At<void*>(session, 0x0)), &At<unsigned char>(session, 0x108), 0x10);
        At<int>(session, 0x118) = 3;
    }

    if (At<int>(session, 0x118) == 3) {
        const int ready = SocketRecordPrefix::Query(
            static_cast<SocketRecordPrefix*>(At<void*>(session, 0x0)), 0x73746174u, nullptr, 0);
        if (ready > 0) {
            At<int>(session, 0x118) = buffer != nullptr ? 0xa : 0x14;
            At<int>(session, 0x11c) = 0;
        } else if (ready < 0) {
            At<int>(session, 0x118) = 0x1002;
            At<int>(session, 0x11c) = 1;
        }
    }

    if (At<int>(session, 0x118) == 0xa) {
        // CLIENT-HELLO: type 1, version 0x0002, cipher-spec length 3,
        // session-id length 0, challenge length, the cipher spec from
        // 0x008C7798 and the challenge.
        const unsigned short spec = NFS_OBJ(rdata_008C7798);
        const unsigned char specLast = Global<unsigned char>(NFS_AT(rdata_008C779A));
        const int challenge = At<int>(buffer, 0x81b4);
        record[0] = 1;
        record[1] = 0;
        record[2] = 2;
        record[3] = 0;
        record[4] = 3;
        record[5] = 0;
        record[6] = 0;
        record[7] = static_cast<unsigned char>(challenge >> 8);
        record[8] = static_cast<unsigned char>(At<int>(buffer, 0x81b4));
        record[9] = static_cast<unsigned char>(spec);
        record[10] = static_cast<unsigned char>(spec >> 8);
        record[11] = specLast;
        ::nfs::CopyBlock(record + 0xc, &At<unsigned char>(buffer, 0x81b8),
                         At<int>(buffer, 0x81b4));
        ::nfs::net::TransportRecordWriter::Append(
            session, record, At<int>(buffer, 0x81b4) + 0xc);
        At<int>(session, 0x118) = 0xb;
    }

    if (At<int>(session, 0x118) == 0xb && RecordArrived859e60(buffer)) {
        // SERVER-HELLO: certificate length at +0x5, cipher-specs length at
        // +0x7, connection-id length at +0x9, the data from +0xB.
        const unsigned char* const hello =
            TransportRecordReader::Verify(session);
        const int certificateLength = (hello[5] << 8) | hello[6];
        const int specsLength = (hello[7] << 8) | hello[8];
        const int idLength = (hello[9] << 8) | hello[10];
        const unsigned char* const certificate = hello + 0xb;
        if (TransportCertificate::Read(
                session, &At<unsigned char>(buffer, 0x81f4), certificate,
                certificateLength) < 0) {
            At<int>(session, 0x118) = 0x1003;
        } else {
            const unsigned char* const specs = certificate + certificateLength;
            At<unsigned char>(buffer, 0x8020) = specs[0];
            At<unsigned char>(buffer, 0x8021) = specs[1];
            At<unsigned char>(buffer, 0x8022) = specs[2];
            At<int>(buffer, 0x81d0) = idLength;
            ::nfs::CopyBlock(&At<unsigned char>(buffer, 0x81d4),
                             specs + specsLength, idLength);
            At<int>(session, 0x118) = 0xc;
            At<int>(buffer, 0x4010) = 0;
            At<int>(buffer, 0x400c) = 0;
        }
    }

    if (At<int>(session, 0x118) == 0xc) {
        // CLIENT-MASTER-KEY.
        const int keyBytes = At<unsigned char>(buffer, 0x8022) >> 3;
        At<int>(buffer, 0x8024) = keyBytes;
        StreamCipherState::StirEntropy(
            &At<unsigned char>(buffer, 0x8028), keyBytes,
            &At<unsigned char>(buffer, 0x86bc));
        ::nfs::net::NetworkMd5State::Reset(context);
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x8028),
            At<int>(buffer, 0x8024));
        ::nfs::net::NetworkMd5State::Append(
            context, reinterpret_cast<const void*>(NFS_AT(zeroDigitToken)), -1);
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x81b8),
            At<int>(buffer, 0x81b4));
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x81d4),
            At<int>(buffer, 0x81d0));
        At<int>(buffer, 0x80a8) = 0x10;
        ::nfs::net::NetworkMd5State::Finish(
            context, &At<unsigned char>(buffer, 0x80ac), 0x10);
        ::nfs::net::StreamCipherState::Schedule(
            &At<unsigned char>(buffer, 0x86bc),
            &At<unsigned char>(buffer, 0x80ac), At<int>(buffer, 0x80a8), 1);
        ::nfs::net::NetworkPublicKeyState::SetKey(
            keyState, &At<unsigned char>(buffer, 0x85b0),
            At<int>(buffer, 0x85ac), &At<unsigned char>(buffer, 0x8638),
            At<int>(buffer, 0x8634));
        ::nfs::net::NetworkPublicKeyState::Pad(
            keyState, &At<unsigned char>(buffer, 0x8028),
            At<int>(buffer, 0x8024));
        ::nfs::net::NetworkPublicKeyState::Run(keyState);

        const int encrypted = At<int>(buffer, 0x85ac);
        record[0] = 2;
        record[1] = At<unsigned char>(buffer, 0x8020);
        record[2] = At<unsigned char>(buffer, 0x8021);
        record[3] = At<unsigned char>(buffer, 0x8022);
        record[4] = 0;
        record[5] = 0;
        record[6] = static_cast<unsigned char>(encrypted >> 8);
        record[7] = static_cast<unsigned char>(At<int>(buffer, 0x85ac));
        record[8] = 0;
        record[9] = 0;
        record[10] = 0;
        ::nfs::CopyBlock(record + 0xa, keyState, At<int>(buffer, 0x85ac));
        ::nfs::net::TransportRecordWriter::Append(
            session, record, At<int>(buffer, 0x85ac) + 0xa);
        At<int>(session, 0x118) = 0xd;
    }

    if (At<int>(session, 0x118) == 0xd && RecordArrived859e60(buffer)) {
        TransportRecordReader::Verify(session);
        At<int>(session, 0x118) = 0xe;
        At<int>(buffer, 0x4010) = 0;
        At<int>(buffer, 0x400c) = 0;
    }

    if (At<int>(session, 0x118) == 0xe) {
        // CLIENT-FINISHED: the second key, then the connection id sent
        // back as a type-3 record.
        ::nfs::net::NetworkMd5State::Reset(context);
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x8028),
            At<int>(buffer, 0x8024));
        ::nfs::net::NetworkMd5State::Append(
            context, str::kSmallDecimalText->one, -1);
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x81b8),
            At<int>(buffer, 0x81b4));
        ::nfs::net::NetworkMd5State::Append(
            context, &At<unsigned char>(buffer, 0x81d4),
            At<int>(buffer, 0x81d0));
        At<int>(buffer, 0x812c) = 0x10;
        ::nfs::net::NetworkMd5State::Finish(
            context, &At<unsigned char>(buffer, 0x8130), 0x10);
        ::nfs::net::StreamCipherState::Schedule(
            &At<unsigned char>(buffer, 0x87be),
            &At<unsigned char>(buffer, 0x8130), At<int>(buffer, 0x812c), 1);
        record[0] = 3;
        ::nfs::CopyBlock(record + 1, &At<unsigned char>(buffer, 0x81d4),
                         At<int>(buffer, 0x81d0));
        ::nfs::net::TransportRecordWriter::Append(
            session, record, At<int>(buffer, 0x81d0) + 1);
        At<int>(session, 0x118) = 0xf;
    }

    if (At<int>(session, 0x118) == 0xf && RecordArrived859e60(buffer)) {
        TransportRecordReader::Verify(session);
        At<int>(buffer, 0x4010) = 0;
        At<int>(buffer, 0x400c) = 0;
        At<int>(session, 0x118) = 0x10;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00859e60, nfs::net::TransportStream::Service);
NFS_DIAGNOSTIC_CODE(0x00859e60, nfs::net::TransportStream::Service);
