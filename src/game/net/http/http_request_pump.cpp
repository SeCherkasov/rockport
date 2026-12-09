#include "game/net/transport/transport_stream.h"
#include "game/net/http/http_request.h"
#include "game/net/http/http_redirect.h"
#include "game/net/http/http_response_head.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::net {

namespace {

struct __attribute__((may_alias)) RequestPumpRecord {
    void* volatile connection;
    unsigned char unk_004[0x608];
    volatile unsigned state;
    volatile unsigned headOnly;
    volatile int status;
    unsigned char unk_618[12];
    volatile unsigned contentLength;
    char* volatile buffer;
    volatile unsigned capacity;
    volatile unsigned position;
    volatile unsigned filled;
    volatile unsigned sourcePosition;
    unsigned char unk_63c[8];
    volatile unsigned timeout;
    volatile unsigned deadline;
    volatile unsigned deadlineExpired;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(RequestPumpRecord, state) == 0x60c);
static_assert(offsetof(RequestPumpRecord, headOnly) == 0x610);
static_assert(offsetof(RequestPumpRecord, status) == 0x614);
static_assert(offsetof(RequestPumpRecord, contentLength) == 0x624);
static_assert(offsetof(RequestPumpRecord, buffer) == 0x628);
static_assert(offsetof(RequestPumpRecord, capacity) == 0x62c);
static_assert(offsetof(RequestPumpRecord, position) == 0x630);
static_assert(offsetof(RequestPumpRecord, filled) == 0x634);
static_assert(offsetof(RequestPumpRecord, sourcePosition) == 0x638);
static_assert(offsetof(RequestPumpRecord, timeout) == 0x644);
static_assert(offsetof(RequestPumpRecord, deadline) == 0x648);
static_assert(offsetof(RequestPumpRecord, deadlineExpired) == 0x64c);
static_assert(sizeof(RequestPumpRecord) == 0x650);

int Signed(unsigned word) {
    int value;
    __builtin_memcpy(&value, &word, sizeof(value));
    return value;
}

char* Offset(char* pointer, unsigned bytes) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(pointer) + bytes);
}

class RequestTurn {
public:
    explicit RequestTurn(RequestPumpRecord& request) : record(request) {}

    void Run() {
        TransportStream::Service(record.connection);
        WatchDeadline();
        CheckConnection();
        SendRequest();
        ReadFirstByte();
        if (!ReadHead()) {
            return;
        }
        ReadBody();
        ReleaseFailedConnection();
    }

private:
    RequestPumpRecord& record;
    static constexpr unsigned kStatus = 0x73746174u;

    void RefreshDeadline() {
        const unsigned now = ::nfs::time::TickCount();
        record.deadline = now + record.timeout;
    }

    void WatchDeadline() {
        const unsigned entering = record.state;
        if (entering != 0u && entering != 6u && entering != 7u) {
            const unsigned now = ::nfs::time::TickCount();
            if (Signed(now - record.deadline) >= 0) {
                record.state = 7u;
                record.deadlineExpired = 1u;
            }
        }
    }

    void CheckConnection() {
        if (record.state != 1u) {
            return;
        }
        const int standing = TransportStream::Query(
            record.connection, kStatus, nullptr, 0);
        if (standing > 0) {
            RefreshDeadline();
            record.state = 2u;
        }
        if (standing < 0) {
            record.state = 7u;
        }
    }

    void SendRequest() {
        if (record.state != 2u) {
            return;
        }
        const unsigned filled = record.filled;
        const char* const buffer = record.buffer;
        void* const connection = record.connection;
        TransportStream::Write(connection, buffer, Signed(filled));
        record.filled = 0u;
        record.state = 3u;
    }

    void ReadFirstByte() {
        if (record.state != 3u) {
            return;
        }
        char first;
        const int taken = TransportStream::Read(
            record.connection, &first, 1);
        if (taken > 0) {
            const unsigned now = ::nfs::time::TickCount();
            const unsigned timeout = record.timeout;
            const char byte = first;
            char* const buffer = record.buffer;
            record.deadline = now + timeout;
            buffer[0] = byte;
            record.filled = 1u;
            record.state = 4u;
        }
        if (taken < 0) {
            record.state = 7u;
        }
    }

    bool ReadHead() {
        if (record.state != 4u) {
            return true;
        }
        const unsigned filled = record.filled;
        const unsigned capacity = record.capacity;
        char* const buffer = record.buffer;
        void* const connection = record.connection;
        const int taken = TransportStream::Read(
            connection, Offset(buffer, filled), Signed(capacity - filled));
        if (taken > 0) {
            RefreshDeadline();
            record.filled = record.filled + static_cast<unsigned>(taken);
        }
        if (taken < 0) {
            record.state = 7u;
        }
        if (record.state != 4u || Signed(record.filled) <= 4) {
            return true;
        }
        if (HttpResponseHead::Parse(&record) < 0) {
            return false;
        }
        if (record.headOnly == 1u) {
            record.state = 6u;
        } else {
            const unsigned expected = record.contentLength;
            record.state = Signed(expected) >= 0
                && Signed(record.sourcePosition) >= Signed(expected) ? 6u : 5u;
        }
        if ((record.status / 100) * 100 == 300) {
            HttpRedirect::Follow(&record);
        }
        return true;
    }

    void ReadBody() {
        if (record.state != 5u) {
            return;
        }
        for (;;) {
            const unsigned filled = record.filled;
            if (Signed(filled) > 0 && record.position == filled) {
                record.filled = 0u;
                record.position = 0u;
            }
            const unsigned used = record.filled;
            const unsigned capacity = record.capacity;
            const int room = Signed(capacity - used);
            if (room <= 0) {
                return;
            }
            char* const destination = Offset(record.buffer, used);
            void* const connection = record.connection;
            const int taken = TransportStream::Read(
                connection, destination, room);
            if (taken > 0) {
                RefreshDeadline();
            }
            if (taken == 0) {
                return;
            }
            if (taken == -1) {
                FinishClosedStream();
                return;
            }
            if (taken < 0) {
                record.state = 7u;
                return;
            }
            // Native8558F3..855911 reads both counters before the first
            // publication, and length between filled and total stores.
            const unsigned freshFilled = record.filled;
            const unsigned freshTotal = record.sourcePosition;
            record.filled = freshFilled + static_cast<unsigned>(taken);
            const unsigned expected = record.contentLength;
            const unsigned total = freshTotal + static_cast<unsigned>(taken);
            record.sourcePosition = total;
            if (Signed(expected) >= 0 && Signed(total) >= Signed(expected)) {
                record.state = 6u;
                return;
            }
            if (record.state != 5u) {
                return;
            }
        }
    }

    void FinishClosedStream() {
        const unsigned expected = record.contentLength;
        if (expected != ~0u && expected != record.sourcePosition) {
            record.state = 7u;
            return;
        }
        void* const connection = record.connection;
        const unsigned total = record.sourcePosition;
        record.contentLength = total;
        TransportStream::Reset(connection);
        record.state = 6u;
    }

    void ReleaseFailedConnection() {
        if (record.state == 7u && TransportStream::Query(
                record.connection, kStatus, nullptr, 0) >= 0) {
            TransportStream::Reset(record.connection);
        }
    }
};

}  // namespace

void HttpRequest::Pump(void* request) {
    RequestTurn(*static_cast<RequestPumpRecord*>(request)).Run();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00855650, nfs::net::HttpRequest::Pump);
NFS_DIAGNOSTIC_CODE(0x00855650, nfs::net::HttpRequest::Pump);
