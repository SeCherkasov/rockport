#include "game/net/http/http_response_head.h"
#include "game/net/http/http_date.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include <cstddef>
#include <cstdint>

namespace nfs::net {
namespace {

// A view of only the fields this parser owns or observes, not a new allocation.
struct __attribute__((may_alias)) ResponseRecord {
    unsigned unk_00;
    char head[0x400];
    unsigned char unk_404[0x208];
    volatile unsigned state;
    unsigned unk_610;
    volatile unsigned status;
    volatile unsigned lastModified;
    volatile unsigned connectionClose;
    volatile unsigned headLength;
    volatile unsigned contentLength;
    char* volatile receiveBuffer;
    unsigned unk_62c;
    volatile unsigned bodyOffset;
    volatile unsigned received;
    volatile unsigned bodyRemaining;
    unsigned char unk_63c[0x14];
    volatile unsigned chunked;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(ResponseRecord, head) == 4);
static_assert(offsetof(ResponseRecord, state) == 0x60c);
static_assert(offsetof(ResponseRecord, status) == 0x614);
static_assert(offsetof(ResponseRecord, lastModified) == 0x618);
static_assert(offsetof(ResponseRecord, connectionClose) == 0x61c);
static_assert(offsetof(ResponseRecord, headLength) == 0x620);
static_assert(offsetof(ResponseRecord, contentLength) == 0x624);
static_assert(offsetof(ResponseRecord, receiveBuffer) == 0x628);
static_assert(offsetof(ResponseRecord, bodyOffset) == 0x630);
static_assert(offsetof(ResponseRecord, received) == 0x634);
static_assert(offsetof(ResponseRecord, bodyRemaining) == 0x638);
static_assert(offsetof(ResponseRecord, chunked) == 0x650);
static_assert(sizeof(ResponseRecord) == 0x654);

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

class ResponseHeadParser {
public:
    explicit ResponseHeadParser(ResponseRecord& request) : record(request) {}

    int Parse() {
        if (!TerminateHead()) {
            return -1;
        }
        // The receive pointer is intentionally read again after the byte stores.
        if (nfs::str::bytes::ComparePrefix(record.receiveBuffer,
                Text(NFS_AT(rdata_008C7604)), 4u) != 0) {
            record.state = 7;
            return -2;
        }
        CopyHead();
        ReadStatus();
        ReadContentMetadata();
        return 0;
    }

private:
    ResponseRecord& record;

    bool TerminateHead() {
        char* const begin = record.receiveBuffer;
        // Native LEA adds received-3 in a 32-bit address word.
        const std::uintptr_t end = reinterpret_cast<std::uintptr_t>(begin)
            + record.received - 3u;
        std::uintptr_t position = reinterpret_cast<std::uintptr_t>(begin);
        if (position == end) {
            return false;
        }
        for (;;) {
            char* const at = reinterpret_cast<char*>(position);
            if (at[0] == '\r' && at[1] == '\n' && at[2] == '\r'
                    && at[3] == '\n') {
                record.headLength = position
                    - reinterpret_cast<std::uintptr_t>(begin) + 4u;
                at[3] = 0;
                at[2] = 0;
                return true;
            }
            ++position;
            if (position == end) {
                return false;
            }
        }
    }

    void CopyHead() {
        FillWords(record.head, 0u, 0x100u);
        str::bytes::CopyPadded(record.head, record.receiveBuffer, 0x3ffu);
        const unsigned headLength = record.headLength;
        const unsigned received = record.received;
        record.bodyOffset = headLength;
        record.bodyRemaining = received - headLength;
    }

    void ReadStatus() {
        const signed char* cursor =
            reinterpret_cast<const signed char*>(record.head);
        signed char c = *cursor;
        if (c != 0) {
            while (c > 0x20) {
                c = *++cursor;
                if (c == 0) {
                    break;
                }
            }
            // High bytes are negative, as in the original signed comparisons.
            while (c != 0 && c <= 0x20) {
                c = *++cursor;
            }
        }
        record.status = 0u;
        c = *cursor;
        while (c >= '0' && c <= '9') {
            const unsigned digit = static_cast<unsigned char>(c) & 0xfu;
            record.status = digit + record.status * 10u;
            c = *++cursor;
        }
    }

    void ReadContentMetadata() {
        record.contentLength = ~0u;
        const signed char* line = reinterpret_cast<const signed char*>(
            ProtocolAscii::FindNoCase(record.head, Text(NFS_AT(rdata_008C75F0))));
        if (line != nullptr) {
            signed char c = *++line;
            while (c >= 0x20) {
                if (c >= '0' && c <= '9') {
                    break;
                }
                c = *++line;
            }
            record.contentLength = 0u;
            c = *line;
            while (c >= '0' && c <= '9') {
                const unsigned digit = static_cast<unsigned char>(c) & 0xfu;
                record.contentLength = digit + record.contentLength * 10u;
                c = *++line;
            }
        }
        record.lastModified = 0u;
        if (const char* const modified = ProtocolAscii::FindNoCase(record.head,
                Text(NFS_AT(rdata_008C75E0)))) {
            record.lastModified = HttpDate::Parse(modified + 0xf);
        }
        if (ProtocolAscii::FindNoCase(record.head, Text(NFS_AT(rdata_008C75C4))) != nullptr) {
            record.chunked = 1u;
        }
        record.connectionClose = ProtocolAscii::FindNoCase(record.head,
            Text(NFS_AT(rdata_008C75B0))) != nullptr ? 1u : 0u;
    }
};

}  // namespace

int HttpResponseHead::Parse(void* request) {
    return ResponseHeadParser(*static_cast<ResponseRecord*>(request)).Parse();
}

}  // namespace nfs::net
