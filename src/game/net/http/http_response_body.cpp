#include "game/net/http/http_request.h"
#include "game/net/http/http_response_body.h"
#include "core/fill.h"
#include "game/string/numbers/integer_parser.h"
#include <cstddef>

namespace nfs::net {

namespace {

struct __attribute__((may_alias)) BodyRecord {
    unsigned char unk_000[0x60c];
    volatile unsigned state;
    volatile unsigned headOnly;
    unsigned char unk_614[0x10];
    volatile unsigned contentLength;
    void* volatile buffer;
    volatile unsigned capacity;
    volatile unsigned position;
    volatile unsigned filled;
    volatile unsigned sourcePosition;
    volatile unsigned chunkRemaining;
    unsigned char unk_640[0x10];
    volatile unsigned chunked;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(BodyRecord, state) == 0x60c);
static_assert(offsetof(BodyRecord, headOnly) == 0x610);
static_assert(offsetof(BodyRecord, contentLength) == 0x624);
static_assert(offsetof(BodyRecord, buffer) == 0x628);
static_assert(offsetof(BodyRecord, capacity) == 0x62c);
static_assert(offsetof(BodyRecord, position) == 0x630);
static_assert(offsetof(BodyRecord, filled) == 0x634);
static_assert(offsetof(BodyRecord, sourcePosition) == 0x638);
static_assert(offsetof(BodyRecord, chunkRemaining) == 0x63c);
static_assert(offsetof(BodyRecord, chunked) == 0x650);
static_assert(sizeof(BodyRecord) == 0x654);

struct __attribute__((may_alias)) ReadArguments {
    void* volatile request;
    void* volatile destination;
    volatile int least;
    volatile int wanted;
};
static_assert(offsetof(ReadArguments, destination) == 4);
static_assert(offsetof(ReadArguments, least) == 8);
static_assert(offsetof(ReadArguments, wanted) == 12);
static_assert(sizeof(ReadArguments) == 16);

int SignedWord(unsigned raw) {
    int value;
    __builtin_memcpy(&value, &raw, sizeof(value));
    return value;
}

unsigned Address(const void* pointer, unsigned offset) {
    return reinterpret_cast<unsigned>(pointer) + offset;
}

class ChunkWindow {
public:
    explicit ChunkWindow(BodyRecord& request) : record(request) {}

    int Take(int room) {
        const unsigned end = record.filled;
        const unsigned position = record.position;
        if (end == position) {
            return 0;
        }
        if (record.chunkRemaining == 0u && !ReadSizeLine(position, end)) {
            return 0;
        }
        const unsigned filled = record.filled;
        int ready = SignedWord(filled - record.position);
        if (ready > room) {
            ready = room;
        }
        const unsigned left = record.chunkRemaining;
        if (ready >= SignedWord(left + 2u)) {
            record.chunkRemaining = 0u;
            return SignedWord(left);
        }
        record.chunkRemaining = left - static_cast<unsigned>(ready);
        return ready;
    }

private:
    BodyRecord& record;

    bool ReadSizeLine(unsigned position, unsigned end) {
        const void* const buffer = record.buffer;
        const unsigned start = Address(buffer, position);
        const unsigned last = Address(buffer, end - 1u);
        unsigned cursor = start;
        // Native compares raw addresses unsigned. If start exceeds last, it
        // skips this loop but still parses unless the addresses are equal.
        while (cursor < last) {
            if (*reinterpret_cast<const unsigned char*>(cursor) == '\r'
                    && *reinterpret_cast<const unsigned char*>(cursor + 1u) == '\n') {
                break;
            }
            ++cursor;
        }
        if (cursor == last) {
            return false;
        }
        const unsigned size = ::nfs::str::numbers::IntegerParser::Parse(
            reinterpret_cast<const char*>(start), nullptr, 16, 0u);
        record.chunkRemaining = size;
        if (size == 0u) {
            record.position = record.filled;
            return false;
        }
        record.position = record.position + (cursor - start) + 2u;
        return true;
    }
};

class BodyRead {
public:
    explicit BodyRead(ReadArguments& original)
        : arguments(original), record(*static_cast<BodyRecord*>(original.request)) {}

    int Run() {
        const unsigned state = record.state;
        if (state == 7u) {
            return -2;
        }
        if (state != 5u && state != 6u) {
            return -3;
        }
        if (record.headOnly == 1u) {
            return -4;
        }
        int wanted = arguments.wanted;
        if (wanted < 1) {
            return 0;
        }
        int least = arguments.least;
        if (least < 1) {
            least = 1;
        }
        if (wanted < least) {
            arguments.wanted = least;
            wanted = least;
        }
        const unsigned capacity = record.capacity;
        if (least > SignedWord(capacity)) {
            least = SignedWord(capacity);
        }
        if (wanted > SignedWord(capacity)) {
            arguments.wanted = SignedWord(capacity);
            wanted = SignedWord(capacity);
        }
        const unsigned position = record.position;
        if (least > SignedWord(capacity - position)) {
            CompactAndPump(position);
            wanted = arguments.wanted;
        }

        int available;
        if (record.chunked == 1u) {
            available = HttpResponseBody::TakeChunk(&record, wanted);
        } else {
            const unsigned end = record.filled;
            available = SignedWord(end - record.position);
            if (available > wanted) {
                available = wanted;
            }
        }
        if (available == 0 && record.state == 6u) {
            return -1;
        }
        if (available < least && record.sourcePosition != record.contentLength) {
            return 0;
        }
        Deliver(available);
        return available;
    }

private:
    ReadArguments& arguments;
    BodyRecord& record;

    void CompactAndPump(unsigned position) {
        const unsigned end = record.filled;
        void* const buffer = record.buffer;
        ::nfs::CopyBlock(buffer, reinterpret_cast<const void*>(
            Address(buffer, position)), end - position);
        // Both words are fresh after a potentially overlapping raw copy.
        const unsigned afterPosition = record.position;
        const unsigned afterEnd = record.filled;
        record.filled = afterEnd - afterPosition;
        record.position = 0u;
        HttpRequest::Pump(&record);
    }

    void Deliver(int available) {
        void* const destination = arguments.destination;
        if (destination != nullptr) {
            const unsigned position = record.position;
            const void* const buffer = record.buffer;
            ::nfs::CopyBlock(destination, reinterpret_cast<const void*>(
                Address(buffer, position)), static_cast<unsigned>(available));
        }
        const unsigned position = record.position;
        const unsigned chunked = record.chunked;
        const unsigned head = position + static_cast<unsigned>(available);
        record.position = head;
        if (chunked == 1u && record.chunkRemaining == 0u) {
            record.position = head + 2u;
        }
    }
};

}  // namespace

int HttpResponseBody::ReadIncoming(void* original) {
    return BodyRead(*static_cast<ReadArguments*>(original)).Run();
}

int HttpResponseBody::TakeChunk(void* request, int room) {
    return ChunkWindow(*static_cast<BodyRecord*>(request)).Take(room);
}

}  // namespace nfs::net
