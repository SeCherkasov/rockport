#include "game/net/transport/protocol_ascii.h"
#include "game/net/transport/transport_stream.h"
#include "game/net/http/http_request.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/time/clock.h"
#include "game/net/original_data/objects.h"
#include <cstddef>

namespace nfs::sweep49 {
// Accepted EAX text input, unused EDX/ECX, and five caller-cleaned words.
const char* NFS_REGPARM3 SplitUrl_854980(const char*, unsigned, unsigned,
    char*, int, char*, int, int*);
}

namespace nfs::net {
int BuildRequest_854af0(void* request, const char* path, const char* host,
    int port, const char* method, int length);

namespace {

struct __attribute__((may_alias)) RequestRecord {
    void* volatile connection;
    char head[0x400];
    unsigned char unk_404[0x100];
    char host[0x100];
    volatile int port;
    volatile unsigned secure;
    volatile unsigned state;
    volatile int headOnly;
    volatile int status;
    volatile unsigned lastModified;
    volatile unsigned closeConnection;
    volatile unsigned headLength;
    volatile unsigned contentLength;
    void* volatile sendBuffer;
    volatile unsigned sendCapacity;
    unsigned unk_630;
    volatile unsigned sendUsed;
    unsigned unk_638;
    volatile unsigned unk_63c;
    volatile unsigned redirects;
    volatile unsigned patience;
    volatile unsigned deadline;
    volatile unsigned deadlineExpired;
    volatile unsigned chunked;
    volatile unsigned reopenFlag;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(RequestRecord, head) == 4);
static_assert(offsetof(RequestRecord, host) == 0x504);
static_assert(offsetof(RequestRecord, port) == 0x604);
static_assert(offsetof(RequestRecord, secure) == 0x608);
static_assert(offsetof(RequestRecord, state) == 0x60c);
static_assert(offsetof(RequestRecord, headOnly) == 0x610);
static_assert(offsetof(RequestRecord, status) == 0x614);
static_assert(offsetof(RequestRecord, lastModified) == 0x618);
static_assert(offsetof(RequestRecord, closeConnection) == 0x61c);
static_assert(offsetof(RequestRecord, headLength) == 0x620);
static_assert(offsetof(RequestRecord, contentLength) == 0x624);
static_assert(offsetof(RequestRecord, sendBuffer) == 0x628);
static_assert(offsetof(RequestRecord, sendCapacity) == 0x62c);
static_assert(offsetof(RequestRecord, sendUsed) == 0x634);
static_assert(offsetof(RequestRecord, unk_63c) == 0x63c);
static_assert(offsetof(RequestRecord, redirects) == 0x640);
static_assert(offsetof(RequestRecord, patience) == 0x644);
static_assert(offsetof(RequestRecord, deadline) == 0x648);
static_assert(offsetof(RequestRecord, deadlineExpired) == 0x64c);
static_assert(offsetof(RequestRecord, chunked) == 0x650);
static_assert(offsetof(RequestRecord, reopenFlag) == 0x654);
static_assert(sizeof(RequestRecord) == 0x658);

struct __attribute__((may_alias)) OpenArguments {
    void* volatile request;
    const char* volatile url;
    volatile int headOnly;
};
static_assert(offsetof(OpenArguments, url) == 4);
static_assert(offsetof(OpenArguments, headOnly) == 8);
static_assert(sizeof(OpenArguments) == 12);

class RequestAddress {
protected:
    RequestAddress(RequestRecord& request, const char* volatile& originalUrl)
        : url(originalUrl), record(request) {}

    const char* volatile& url;
    RequestRecord& record;
    int port;
    char scheme[0x40];
    char host[0x100];

    void SplitAddress() {
        ::nfs::ZeroWordsBlock(record.head, 0x100u);
        // Capture after clearing the head, before the ten state publications.
        const char* const text = url;
        record.state = 0u;
        record.status = -1;
        record.lastModified = 0u;
        record.contentLength = 0u;
        record.headLength = 0u;
        record.unk_63c = 0u;
        record.redirects = 0u;
        record.deadlineExpired = 0u;
        record.chunked = 0u;
        record.headOnly = 0;
        // SplitUrl initializes the private scheme, host and port. Its reply is
        // published to the caller's original URL word, before any reset callback.
        url = ::nfs::sweep49::SplitUrl_854980(text, 0u, 0u,
            scheme, sizeof(scheme), host, sizeof(host), &port);
    }

    void PrepareConnection() {
        if (ProtocolAscii::CompareNoCase(host, record.host) != 0) {
            TransportStream::Reset(record.connection);
            record.state = 0u;
        }
        // The second test observes the first reset's publications.
        if (!(record.state == 6u && record.closeConnection == 0u
                && record.connection != nullptr)) {
            TransportStream::Reset(record.connection);
            record.state = 0u;
        }
    }

    bool CanReuse(unsigned secure, int heldPort) {
        return record.state == 6u
            && ProtocolAscii::CompareNoCase(host, record.host) == 0
            && record.secure == secure && record.port == heldPort;
    }

    void Connect(unsigned secure, int heldPort) {
        ::nfs::CopyText(record.host, host);
        void* const connection = record.connection;
        record.port = heldPort;
        // Preserve the accepted options word's raw 0/1 value, not a new object.
        TransportStream::Open(connection, static_cast<int>(secure), host,
            0u, heldPort);
        record.state = 1u;
    }
};

class RequestOpening : private RequestAddress {
public:
    explicit RequestOpening(OpenArguments& actual)
        : RequestAddress(*static_cast<RequestRecord*>(actual.request), actual.url),
          arguments(actual) {}

    int Run() {
        SplitAddress();
        if (host[0] == 0) {
            record.state = 7u;
            return -1;
        }
        PrepareConnection();

        // Native8551FD/213/219: head, port, and then the fresh original path.
        const int headOnly = arguments.headOnly;
        const char* const method = reinterpret_cast<const char*>(headOnly == 0
            ? NFS_AT(rdata_008C7614) : NFS_AT(rdata_008C761C));
        const int heldPort = port;
        const char* const path = arguments.url;
        if (BuildRequest_854af0(&record, path, host, heldPort, method, 0) < 0) {
            return -2;
        }

        const unsigned reopen = record.reopenFlag + 1u;
        record.headOnly = headOnly;
        record.reopenFlag = reopen;
        const unsigned secure = ProtocolAscii::CompareNoCase(scheme,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C760C))) == 0 ? 1u : 0u;
        const unsigned now = ::nfs::time::TickCount();
        record.deadline = now + record.patience;

        if (CanReuse(secure, heldPort)) {
            record.state = 2u;
        } else {
            Connect(secure, heldPort);
        }
        HttpRequest::Pump(&record);
        return 0;
    }

private:
    OpenArguments& arguments;
};

struct __attribute__((may_alias)) SendArguments {
    void* volatile request;
    const char* volatile url;
    const char* volatile body;
    volatile int length;
    volatile int put;
};
static_assert(offsetof(SendArguments, url) == 4);
static_assert(offsetof(SendArguments, body) == 8);
static_assert(offsetof(SendArguments, length) == 12);
static_assert(offsetof(SendArguments, put) == 16);
static_assert(sizeof(SendArguments) == 20);

// Interpret a native signed comparison without introducing signed overflow.
int SignedWord(unsigned word) {
    int value;
    __builtin_memcpy(&value, &word, sizeof(value));
    return value;
}

class RequestPosting : private RequestAddress {
public:
    explicit RequestPosting(SendArguments& actual)
        : RequestAddress(*static_cast<RequestRecord*>(actual.request), actual.url),
          arguments(actual) {}

    int Run() {
        port = 0;
        SplitAddress();
        if (host[0] == 0) {
            record.state = 7u;
            return -1;
        }
        PrepareConnection();
        const char* const body = arguments.body;
        int wanted = arguments.length;
        if (body != nullptr && wanted < 0) {
            wanted = SignedWord(::nfs::TextLength(body));
        }
        const char* const method = reinterpret_cast<const char*>(arguments.put != 0
            ? NFS_AT(rdata_008C7638) : NFS_AT(rdata_008C7630));
        const int buildPort = port;
        const char* const path = arguments.url;
        if (BuildRequest_854af0(&record, path, host, buildPort, method, wanted) < 0) {
            return -2;
        }

        int connectionPort = buildPort;
        const int taken = StageBody(wanted, connectionPort);
        record.reopenFlag = record.reopenFlag + 1u;
        const unsigned secure = ProtocolAscii::CompareNoCase(scheme,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C760C))) == 0 ? 1u : 0u;
        const unsigned now = ::nfs::time::TickCount();
        record.deadline = now + record.patience;
        if (CanReuse(secure, connectionPort)) {
            record.state = 2u;
        } else {
            Connect(secure, connectionPort);
        }
        HttpRequest::Pump(&record);
        return taken;
    }

private:
    SendArguments& arguments;

    int StageBody(int wanted, int& connectionPort) {
        // The test and the source used for copying are separate actual reads.
        if (arguments.body == nullptr || wanted == 0) {
            return 0;
        }
        const unsigned used = record.sendUsed;
        const int room = SignedWord(record.sendCapacity - used);
        const int taken = wanted > room ? room : wanted;
        void* const buffer = record.sendBuffer;
        const char* const source = arguments.body;
        void* const destination = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(buffer) + used);
        ::nfs::CopyBlock(destination, source, static_cast<unsigned>(taken));
        const unsigned afterCopy = record.sendUsed;
        // Native855D01 reloads the private port only on this copying path.
        connectionPort = port;
        record.sendUsed = afterCopy + static_cast<unsigned>(taken);
        return taken;
    }
};

}  // namespace

int HttpRequest::OpenIncoming(void* original) {
    return RequestOpening(*static_cast<OpenArguments*>(original)).Run();
}

int HttpRequest::SendIncoming(void* original) {
    return RequestPosting(*static_cast<SendArguments*>(original)).Run();
}

}  // namespace nfs::net
