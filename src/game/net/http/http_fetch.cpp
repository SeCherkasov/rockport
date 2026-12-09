#include "game/net/transport/socketrecordprefix.h"
#include "game/string/byte_string.h"
#include "game/net/http/http_fetch.h"
#include "core/fill.h"
#include "game/time/clock.h"
#include "game/net/original_data/objects.h"
#include <cstddef>


namespace nfs::net {

namespace {

struct __attribute__((may_alias)) NameLookup {
    unsigned unk_00;
    volatile unsigned address;
    int (*volatile step)(void*);
    int (*volatile release)(void*);
};
static_assert(offsetof(NameLookup, address) == 4);
static_assert(offsetof(NameLookup, step) == 8);
static_assert(offsetof(NameLookup, release) == 12);
static_assert(sizeof(NameLookup) == 16);

struct __attribute__((may_alias)) FetchRecord {
    void* volatile socket;
    NameLookup* volatile lookup;
    unsigned char unk_008[0x104];
    volatile unsigned address;
    volatile unsigned port;
    volatile unsigned state;
    unsigned unk_118;
    volatile unsigned status;
    volatile unsigned unk_120;
    volatile unsigned closeConnection;
    volatile unsigned headLength;
    volatile unsigned contentLength;
    char* volatile buffer;
    volatile unsigned capacity;
    volatile unsigned bodyStart;
    volatile unsigned filled;
    volatile unsigned bodyBytes;
    volatile unsigned attempts;
    volatile unsigned timeout;
    volatile unsigned deadline;
    volatile unsigned deadlineExpired;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(FetchRecord, lookup) == 4);
static_assert(offsetof(FetchRecord, address) == 0x10c);
static_assert(offsetof(FetchRecord, port) == 0x110);
static_assert(offsetof(FetchRecord, state) == 0x114);
static_assert(offsetof(FetchRecord, status) == 0x11c);
static_assert(offsetof(FetchRecord, unk_120) == 0x120);
static_assert(offsetof(FetchRecord, closeConnection) == 0x124);
static_assert(offsetof(FetchRecord, headLength) == 0x128);
static_assert(offsetof(FetchRecord, contentLength) == 0x12c);
static_assert(offsetof(FetchRecord, buffer) == 0x130);
static_assert(offsetof(FetchRecord, capacity) == 0x134);
static_assert(offsetof(FetchRecord, bodyStart) == 0x138);
static_assert(offsetof(FetchRecord, filled) == 0x13c);
static_assert(offsetof(FetchRecord, bodyBytes) == 0x140);
static_assert(offsetof(FetchRecord, attempts) == 0x144);
static_assert(offsetof(FetchRecord, timeout) == 0x148);
static_assert(offsetof(FetchRecord, deadline) == 0x14c);
static_assert(offsetof(FetchRecord, deadlineExpired) == 0x150);
static_assert(sizeof(FetchRecord) == 0x154);

int Signed(unsigned word) {
    int result;
    __builtin_memcpy(&result, &word, sizeof(result));
    return result;
}

char* Offset(const void* pointer, unsigned bytes) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(pointer) + bytes);
}

void RefreshDeadline(FetchRecord& record) {
    const unsigned now = ::nfs::time::TickCount();
    record.deadline = now + record.timeout;
}

void CloseHeld(FetchRecord& record, void* socket) {
    if (socket != nullptr) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(socket), 2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(record.socket));
    }
}

void ReadDigits(volatile unsigned& field, const char* cursor) {
    field = 0u;
    for (;;) {
        const signed char digit = static_cast<signed char>(*cursor);
        if (digit < '0' || digit > '9') {
            return;
        }
        const unsigned old = field;
        ++cursor;
        field = old * 10u + (static_cast<unsigned char>(digit) & 15u);
    }
}

class FetchTurn {
public:
    explicit FetchTurn(FetchRecord& fetch) : record(fetch) {}

    char* Run() {
        WatchDeadline();
        ResolveName();
        if (!BeginConnection()) {
            return nullptr;
        }
        CheckConnection();
        SendRequest();
        if (!ReadFirstByte()) {
            return nullptr;
        }
        if (record.state == 5u) {
            const HeadResult result = ReadHead();
            if (result == HeadResult::Stop) {
                return nullptr;
            }
            if (result == HeadResult::Complete) {
                return completed;
            }
        }
        if (record.state != 6u) {
            return nullptr;
        }
        return ReadBody();
    }

private:
    enum class HeadResult { Continue, Stop, Complete };
    FetchRecord& record;
    char* completed;

    void WatchDeadline() {
        const unsigned entering = record.state;
        if (entering != 0u && entering != 7u && entering != 8u) {
            const unsigned now = ::nfs::time::TickCount();
            if (Signed(now - record.deadline) >= 0) {
                record.state = 8u;
                record.deadlineExpired = 1u;
            }
        }
    }

    void ResolveName() {
        if (record.state != 1u) {
            return;
        }
        NameLookup* lookup = record.lookup;
        if (lookup == nullptr) {
            return;
        }
        const int first = lookup->step(lookup);
        lookup = record.lookup;
        if (first < 0) {
            lookup->release(lookup);
            record.state = 8u;
            record.lookup = nullptr;
        } else if (lookup->step(lookup) > 0) {
            lookup = record.lookup;
            record.address = lookup->address;
            lookup->release(lookup);
            record.lookup = nullptr;
        }
    }

    bool BeginConnection() {
        if (record.state != 1u || record.address == 0u) {
            return true;
        }
        CloseHeld(record, record.socket);
        const unsigned attempts = record.attempts;
        record.socket = nullptr;
        record.attempts = attempts - 1u;
        if (Signed(attempts) < 0) {
            record.state = 8u;
            return false;
        }
        void* const socket = SocketRecordPrefix::Open(2, 1, 0);
        record.socket = socket;
        if (socket == nullptr) {
            return true;
        }
        const unsigned host = record.address;
        const unsigned port = record.port;
        unsigned char address[16];
        address[0] = 2;
        address[1] = 0;
        address[2] = static_cast<unsigned char>(port >> 8);
        address[4] = static_cast<unsigned char>(host >> 24);
        address[5] = static_cast<unsigned char>(host >> 16);
        address[6] = static_cast<unsigned char>(host >> 8);
        address[7] = static_cast<unsigned char>(host);
        // Native8633B0 reads the low byte separately, after the high word.
        address[3] = *reinterpret_cast<volatile unsigned char*>(&record.port);
        for (unsigned i = 8; i != 16; ++i) {
            address[i] = 0;
        }
        SocketRecordPrefix::Connect(reinterpret_cast<SocketRecordPrefix*>(socket), address, sizeof(address));
        record.filled = 0u;
        record.state = 2u;
        RefreshDeadline(record);
        return true;
    }

    void CheckConnection() {
        if (record.state == 2u && SocketRecordPrefix::Query(
                static_cast<SocketRecordPrefix*>(record.socket), 0x73746174u, nullptr, 0) > 0) {
            record.state = 3u;
        }
    }

    void SendRequest() {
        if (record.state != 3u) {
            return;
        }
        const char* const request = record.buffer;
        const int length = Signed(::nfs::TextLength(request));
        HttpFetch::Send(&record, request, length);
        record.state = 4u;
    }

    bool ReadFirstByte() {
        if (record.state != 4u) {
            return true;
        }
        char first;
        const int got = SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<SocketRecordPrefix*>(record.socket), &first, 1, 0, nullptr, nullptr);
        if (got > 0) {
            RefreshDeadline(record);
            char* const buffer = record.buffer;
            buffer[0] = first;
            record.filled = 1u;
            record.state = 5u;
        }
        if (got < 0) {
            record.state = 1u;
            return false;
        }
        return true;
    }

    HeadResult ReadHead() {
        const unsigned used = record.filled;
        const unsigned capacity = record.capacity;
        char* const buffer = record.buffer;
        const int got = SocketRecordPrefix::ReceiveDatagram(
            reinterpret_cast<SocketRecordPrefix*>(record.socket),
            Offset(buffer, used), Signed(capacity - used), 0, nullptr, nullptr);
        if (got > 0) {
            RefreshDeadline(record);
        }
        if (got < 0) {
            void* const socket = record.socket;
            record.state = 8u;
            CloseHeld(record, socket);
            record.socket = nullptr;
            return HeadResult::Stop;
        }
        record.filled = record.filled + static_cast<unsigned>(got);
        if (record.state != 5u) {
            return HeadResult::Continue;
        }
        const unsigned filled = record.filled;
        if (Signed(filled) <= 4) {
            return HeadResult::Continue;
        }
        char* const head = record.buffer;
        const unsigned stop = reinterpret_cast<unsigned>(head) + filled - 3u;
        char* scan = head;
        while (reinterpret_cast<unsigned>(scan) != stop) {
            if (scan[0] == '\r' && scan[1] == '\n'
                    && scan[2] == '\r' && scan[3] == '\n') {
                break;
            }
            scan = Offset(scan, 1u);
        }
        if (reinterpret_cast<unsigned>(scan) == stop) {
            return HeadResult::Stop;
        }
        record.headLength = reinterpret_cast<unsigned>(scan)
            - reinterpret_cast<unsigned>(head) + 4u;
        scan[3] = 0;
        scan[2] = 0;
        const char* const line = record.buffer;
        if (line[0] != 'H' || line[1] != 'T' || line[2] != 'T' || line[3] != 'P') {
            HttpFetch::Close(&record);
            record.state = 8u;
            return HeadResult::Stop;
        }
        ParseHead(line);
        const unsigned declared = record.contentLength;
        if (Signed(declared) >= 0) {
            const unsigned usedNow = record.filled;
            const unsigned header = record.headLength;
            if (declared == usedNow - header) {
                record.bodyStart = header;
                char* const bytes = record.buffer;
                record.state = 7u;
                *Offset(bytes, usedNow) = 0;
                const unsigned start = record.bodyStart;
                completed = Offset(record.buffer, start);
                return HeadResult::Complete;
            }
        }
        const unsigned usedNow = record.filled;
        const unsigned header = record.headLength;
        record.state = 6u;
        record.bodyBytes = usedNow - header;
        return HeadResult::Continue;
    }

    void ParseHead(const char* line) {
        const char* cursor = line;
        while (static_cast<signed char>(*cursor) > 0x20) {
            cursor = Offset(cursor, 1u);
        }
        while (*cursor != 0 && static_cast<signed char>(*cursor) <= 0x20) {
            cursor = Offset(cursor, 1u);
        }
        ReadDigits(record.status, cursor);
        record.contentLength = ~0u;
        const char* const found = ::nfs::str::bytes::FindSubstring(line,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C75F0)));
        if (found != nullptr) {
            const char* value = Offset(found, 1u);
            while (static_cast<signed char>(*value) >= 0x20
                    && !(static_cast<signed char>(*value) >= '0'
                        && static_cast<signed char>(*value) <= '9')) {
                value = Offset(value, 1u);
            }
            ReadDigits(record.contentLength, value);
        }
        const char* const closingLine = record.buffer;
        record.unk_120 = 0u;
        const char* const closing = ::nfs::str::bytes::FindSubstring(closingLine,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C75B0)));
        const unsigned crLength = record.headLength;
        char* const crBuffer = record.buffer;
        record.closeConnection = closing != nullptr ? 1u : 0u;
        *Offset(crBuffer, crLength - 2u) = '\r';
        const unsigned lfLength = record.headLength;
        char* const lfBuffer = record.buffer;
        *Offset(lfBuffer, lfLength - 1u) = '\n';
    }

    char* ReadBody() {
        const unsigned used = record.filled;
        const int room = Signed(record.capacity - used);
        if (room <= 0) {
            return nullptr;
        }
        char* const destination = Offset(record.buffer, used);
        const int got = HttpFetch::Receive(&record, destination, room);
        if (got == 0) {
            return nullptr;
        }
        if (got == -1) {
            const unsigned declared = record.contentLength;
            if (declared == ~0u || declared == record.bodyBytes) {
                record.contentLength = record.bodyBytes;
                HttpFetch::Close(&record);
                record.state = 7u;
            } else {
                record.state = 8u;
                HttpFetch::Close(&record);
            }
        } else if (got < 0) {
            record.state = 8u;
            HttpFetch::Close(&record);
        } else {
            const unsigned usedNow = record.filled;
            const unsigned bodyNow = record.bodyBytes;
            record.filled = usedNow + static_cast<unsigned>(got);
            record.bodyBytes = bodyNow + static_cast<unsigned>(got);
        }
        const unsigned declared = record.contentLength;
        if (Signed(declared) < 0 || Signed(record.bodyBytes) < Signed(declared)) {
            return nullptr;
        }
        const unsigned usedNow = record.filled;
        char* const bytes = record.buffer;
        record.state = 7u;
        *Offset(bytes, usedNow) = 0;
        char* const freshBuffer = record.buffer;
        const unsigned start = record.bodyStart;
        return Offset(freshBuffer, start);
    }
};

}  // namespace

char* NFS_THISCALL HttpFetch::Pump(void* fetch) {
    return FetchTurn(*static_cast<FetchRecord*>(fetch)).Run();
}

void HttpFetch::Close(void* fetch) {
    auto& record = *static_cast<FetchRecord*>(fetch);
    CloseHeld(record, record.socket);
    record.socket = nullptr;
}

int HttpFetch::Send(void* fetch, const void* bytes, int length) {
    auto& record = *static_cast<FetchRecord*>(fetch);
    const int sent = SocketRecordPrefix::SendPacket(
        reinterpret_cast<SocketRecordPrefix*>(record.socket),
        static_cast<unsigned char*>(const_cast<void*>(bytes)), length, 0, nullptr, 0);
    if (sent > 0) {
        RefreshDeadline(record);
    }
    return sent;
}

int HttpFetch::Receive(void* fetch, void* bytes, int room) {
    auto& record = *static_cast<FetchRecord*>(fetch);
    const int got = SocketRecordPrefix::ReceiveDatagram(
        reinterpret_cast<SocketRecordPrefix*>(record.socket),
        static_cast<char*>(bytes), room, 0, nullptr, nullptr);
    if (got > 0) {
        RefreshDeadline(record);
    }
    return got;
}

}  // namespace nfs::net
