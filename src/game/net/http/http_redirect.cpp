#include "game/net/http/http_request.h"
#include "game/net/http/http_redirect.h"
#include "game/net/transport/protocol_ascii.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include <cstddef>

namespace nfs::net {
namespace {

struct __attribute__((may_alias)) RedirectRecord {
    unsigned unk_00;
    char head[0x400];
    unsigned char unk_404[0x208];
    volatile unsigned state;
    volatile int headOnly;
    unsigned char unk_614[0x2c];
    volatile unsigned redirects;
    unsigned char unk_644[0x10];
    volatile unsigned reopenFlag;
};
static_assert(sizeof(unsigned) == 4 && sizeof(int) == 4);
static_assert(offsetof(RedirectRecord, head) == 4);
static_assert(offsetof(RedirectRecord, state) == 0x60c);
static_assert(offsetof(RedirectRecord, headOnly) == 0x610);
static_assert(offsetof(RedirectRecord, redirects) == 0x640);
static_assert(offsetof(RedirectRecord, reopenFlag) == 0x654);
static_assert(sizeof(RedirectRecord) == 0x658);

class RedirectOperation {
public:
    explicit RedirectOperation(RedirectRecord& request) : record(request) {}

    void Follow() {
        const char* const line = ProtocolAscii::FindNoCase(record.head,
            reinterpret_cast<const char*>(NFS_AT(rdata_008C7624)));
        if (line == nullptr || !ClaimRedirect()) {
            record.state = 7u;
            return;
        }
        const char* const target = SkipFieldName(line);
        char url[0x200];
        const unsigned length = CopyTarget(url, target);
        // Native855615 captures this word before the terminator/flag stores.
        const int headOnly = record.headOnly;
        url[length] = 0;
        record.reopenFlag = 0u;
        HttpRequest::Open(&record, url, headOnly);
    }

private:
    RedirectRecord& record;

    bool ClaimRedirect() {
        // INC wraps before the signed comparison; signed C++ overflow is avoided.
        const unsigned next = record.redirects + 1u;
        record.redirects = next;
        int signedNext;
        __builtin_memcpy(&signedNext, &next, sizeof(signedNext));
        return signedNext <= 3;
    }

    static const char* SkipFieldName(const char* cursor) {
        if (*cursor != 0) {
            for (;;) {
                // The first separator is exactly a space, not any blank byte.
                if (*cursor == ' ') {
                    while (*cursor != 0
                            && static_cast<signed char>(*cursor) <= ' ') {
                        ++cursor;
                    }
                    break;
                }
                ++cursor;
                if (*cursor == 0) {
                    break;
                }
            }
        }
        return cursor;
    }

    static unsigned CopyTarget(char* url, const char* cursor) {
        unsigned length = 0;
        signed char c = static_cast<signed char>(*cursor);
        while (c > ' ' && length < 0x1ffu) {
            ++cursor;
            url[length] = static_cast<char>(c);
            c = static_cast<signed char>(*cursor);
            ++length;
        }
        return length;
    }
};

}  // namespace

void HttpRedirect::Follow(void* request) {
    RedirectOperation(*static_cast<RedirectRecord*>(request)).Follow();
}

}  // namespace nfs::net
