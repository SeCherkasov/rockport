#include "game/file/archives/jdlz_encoder.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/lz_match_index.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include <bit>
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) JdlzEncodingArguments {
    const unsigned char* source;
    int remaining;
    unsigned char* destination;
};
static_assert(sizeof(JdlzEncodingArguments) == 12);
static_assert(offsetof(JdlzEncodingArguments, source) == 0);
static_assert(offsetof(JdlzEncodingArguments, remaining) == 4);
static_assert(offsetof(JdlzEncodingArguments, destination) == 8);

namespace {
using Address = std::uintptr_t;
static_assert(sizeof(Address) == 4);
using MatchNode = LzMatchNode;
using MatchChain = LzMatchIndex;
struct __attribute__((packed, may_alias)) Word { unsigned value; };
static_assert(sizeof(MatchNode) == 16);
static_assert(offsetof(MatchNode, position) == 0);
static_assert(offsetof(MatchNode, text) == 4);
static_assert(offsetof(MatchNode, previous) == 8);
static_assert(offsetof(MatchNode, next) == 12);
static_assert(sizeof(MatchChain) == 12);
static_assert(offsetof(MatchChain, nodes) == 0);
static_assert(offsetof(MatchChain, buckets) == 4);
static_assert(offsetof(MatchChain, capacity) == 8);

int Signed(unsigned value) { return std::bit_cast<int>(value); }
unsigned Bits(int value) { return std::bit_cast<unsigned>(value); }
unsigned char ReadByte(Address address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void WriteByte(Address address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
void ClearWords(void* base, unsigned count) {
    Address cursor = reinterpret_cast<Address>(base);
    while (count != 0) {
        reinterpret_cast<volatile Word*>(cursor)->value = 0;
        cursor += 4;
        --count;
    }
}
unsigned HashThree(Address source) {
    unsigned hash = static_cast<unsigned>(ReadByte(source + 2)) << 4;
    hash ^= ReadByte(source + 1);
    hash <<= 4;
    hash ^= ReadByte(source);
    return (hash * 0xfffffe5fu) & 0x1fffu;
}

class FlagPlane {
public:
    void Begin(Address slot) { destination = slot; }
    void Append(bool set) {
        pending >>= 1;
        if (!set) pending &= 0x7f7fu;
    }
    void FlushFull(Address& output) {
        if (pending >= 0x100u) return;
        const Address previous = destination;
        destination = output;
        WriteByte(previous, static_cast<unsigned char>(pending));
        pending = 0xff00u;
        output += 1;
    }
    void Finish() {
        while ((pending & 0xff00u) != 0) pending >>= 1;
        WriteByte(destination, static_cast<unsigned char>(pending));
    }
private:
    Address destination = 0;
    unsigned pending = 0xff00u;
};

struct Match {
    int length = 2;
    volatile MatchNode* node = nullptr;
};

class JdlzEncoding {
public:
    explicit JdlzEncoding(volatile JdlzEncodingArguments& input) : incoming(input) {}
    unsigned Run() {
        AllocateWorkspace();
        InitializeBlock();
        if (plainBytes >= 0) {
            cursor = reinterpret_cast<Address>(incoming.source);
            ProcessSource();
            releaseNodes = chain.nodes;
        }
        literalPlane.Finish();
        distancePlane.Finish();
        const unsigned total = output - destination;
        Header().storedLength = total;
        // Native has normal-path release only; no new unwind cleanup policy.
        memory::runtime::Release(releaseNodes);
        memory::runtime::Release(bucketHeads);
        return total;
    }
private:
    volatile CompressedBlockHeader& Header() const {
        return *reinterpret_cast<volatile CompressedBlockHeader*>(destination);
    }
    void AllocateWorkspace() {
        chain.capacity = 0x810;
        releaseNodes = static_cast<MatchNode*>(memory::runtime::Allocate(0x8100));
        chain.nodes = releaseNodes;
        bucketHeads = static_cast<MatchNode**>(memory::runtime::Allocate(0x8000));
        // Destination is held after the second allocation, before clearing;
        // the original size word is loaded after both clears.
        destination = reinterpret_cast<Address>(incoming.destination);
        ClearWords(releaseNodes, 0x2040);
        ClearWords(bucketHeads, 0x2000);
        plainBytes = incoming.remaining;
        chain.buckets = bucketHeads;
    }
    void InitializeBlock() {
        literalPlane.Begin(destination + CompressedBlockHeader::kSize);
        distancePlane.Begin(destination + CompressedBlockHeader::kSize + 1u);
        output = destination + CompressedBlockHeader::kJdlzPrefixBytes;
        Header().tag = CompressedBlockTag::Jdlz;
        Header().version = CompressedBlockHeader::kJdlzVersion;
        Header().headerBytes = CompressedBlockHeader::kSize;
        Header().formatWord = 0;
        Header().plainBytes = Bits(plainBytes);
        Header().storedLength = 0;
    }
    Match FindMatch(int remaining) {
        const int limit = remaining < 0x1002 ? remaining : 0x1002;
        auto* const slot = reinterpret_cast<MatchNode* volatile*>(
            reinterpret_cast<Address>(bucketHeads) + HashThree(cursor) * 4u);
        volatile MatchNode* node = *slot;
        Match best;
        while (node != nullptr && best.length < 0x1002) {
            const Address candidate = reinterpret_cast<Address>(node->text);
            int matched = 0;
            if (limit > 3) {
                do {
                    const unsigned left = reinterpret_cast<const volatile Word*>(
                        candidate + Bits(matched))->value;
                    const unsigned right = reinterpret_cast<const volatile Word*>(
                        cursor + Bits(matched))->value;
                    if (left != right) break;
                    matched += 4;
                } while (matched + 3 < limit);
            }
            const Address byteCandidate = reinterpret_cast<Address>(node->text);
            while (matched < limit) {
                const unsigned char left = ReadByte(byteCandidate + Bits(matched));
                const unsigned char right = ReadByte(cursor + Bits(matched));
                if (left != right) break;
                ++matched;
            }
            if (matched > best.length) {
                if (matched <= 0x22 ||
                    Signed(position - Bits(node->position)) < 0x10 ||
                    best.length <= 0x22) {
                    best.length = matched;
                    best.node = node;
                }
            }
            node = node->next;
            // EBP is restored from the actual destination word after each
            // candidate. Keep that late read, even for the last chain node.
            destination = reinterpret_cast<Address>(incoming.destination);
        }
        return best;
    }
    void InsertCurrent() {
        LzMatchIndex::Rebind(const_cast<MatchChain*>(&chain),
            reinterpret_cast<const unsigned char*>(cursor), Signed(position));
        cursor += 1;
        position += 1;
    }
    void EmitMatch(const Match& match) {
        const int distance = Signed(position - Bits(match.node->position) - 1u);
        literalPlane.Append(true);
        int length = match.length;
        unsigned char first;
        unsigned char second;
        if (distance >= 0x10) {
            if (length > 0x22) length = 0x22;
            distancePlane.Append(false);
            const unsigned encoded = Bits(distance) - 16u;
            second = static_cast<unsigned char>(encoded);
            first = static_cast<unsigned char>(((encoded >> 3) & 0xe0u) |
                static_cast<unsigned char>(length - 3));
        } else {
            distancePlane.Append(true);
            second = static_cast<unsigned char>(length - 3);
            first = static_cast<unsigned char>(
                ((static_cast<unsigned>(length - 3) >> 4) & 0xf0u) |
                static_cast<unsigned char>(distance));
        }
        WriteByte(output + 1, second);
        const int remaining = incoming.remaining;
        WriteByte(output, first);
        output += 2;
        incoming.remaining = Signed(Bits(remaining) - static_cast<unsigned>(length));
        for (int left = length; left != 0; --left) InsertCurrent();
    }
    void EmitLiteral() {
        // Insertion precedes the source byte load and the fresh size word.
        LzMatchIndex::Rebind(const_cast<MatchChain*>(&chain),
            reinterpret_cast<const unsigned char*>(cursor), Signed(position));
        const unsigned char value = ReadByte(cursor);
        const int remaining = incoming.remaining;
        WriteByte(output, value);
        output += 1;
        literalPlane.Append(false);
        cursor += 1;
        position += 1;
        incoming.remaining = Signed(Bits(remaining) - 1u);
    }
    void ProcessSource() {
        int remaining = plainBytes;
        for (;;) {
            const Match match = FindMatch(remaining);
            if (match.length > 2) EmitMatch(match);
            else EmitLiteral();
            // The native retains the post-insertion remaining count across
            // both flag writes, which may alias the incoming argument word.
            remaining = incoming.remaining;
            literalPlane.FlushFull(output);
            distancePlane.FlushFull(output);
            counter += 1;
            if ((counter & 0x1fffu) == 0) {
                const int numerator = Signed(Bits(remaining) * 10u);
                const int tenths = Signed(10u - Bits(numerator / plainBytes));
                if (tenths != progress) progress = tenths;
            }
            bucketHeads = chain.buckets;
            if (remaining < 0) break;
            remaining = incoming.remaining;
        }
    }
    volatile JdlzEncodingArguments& incoming;
    volatile MatchChain chain{};
    MatchNode* releaseNodes = nullptr;
    MatchNode** bucketHeads = nullptr;
    Address destination = 0;
    Address cursor = 0;
    Address output = 0;
    unsigned position = 0;
    unsigned counter = 0;
    int plainBytes = 0;
    volatile int progress = 0;
    FlagPlane literalPlane;
    FlagPlane distancePlane;
};
} // namespace

__attribute__((noipa)) unsigned JdlzEncoder::EncodeIncoming(
    volatile JdlzEncodingArguments& arguments) {
    return JdlzEncoding(arguments).Run();
}
} // namespace nfs::file
