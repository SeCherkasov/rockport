#include <array>

#include "game/net/transport/transport_stream.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/transport/network_word_order.h"
#include "game/net/transport/stream_cipher_pair.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/time/clock.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Pump_851c50(void* record);
}  // namespace nfs::net



// 0x0083A670 is ours; see src/game/net/legacy/findnamedvalue.cpp. An OriginalAt call
// on it would come straight back here.
namespace nfs::net {
}  // namespace nfs::net

// The networking block at 0x00851000..0x00854000: the socket-like record the
// game keeps for a UDP endpoint, the chained hash table the same block uses
// for its name and handle indexes, and the pair of ciphers that sits between
// them -- a CRC-driven shuffle of a 256 byte state and the stream that walks
// it. They are one file because they are one page of the image and they call
// each other: the table is what the endpoints are held in, the cipher is what
// the endpoint's payload goes through, and the two message posters at the end
// read their numbers out of the game's config and hand them to the same
// dispatcher at 0x008405D0.
//
// The table's shape is the one src/game/net/legacy/setpair24.cpp already spells
// out for 0x00853010: +0x00 is the live count, +0x04 and +0x08 are two
// independent walking cursors, +0x0C the record a walk stopped on, +0x10 the
// modulus, +0x14 the bucket array, +0x18 the list of allocated blocks and
// +0x1C the free list. A record is twelve bytes: +0x00 next, +0x04 value,
// +0x08 key. Two of the inserts differ only in where the bucket comes from --
// 0x00852DA0 hashes a string through 0x00852D60, 0x00852F20 takes the
// remainder of |key| itself -- and both take the same signed division that
// leaves17.cpp describes, so the same `0u - key` spelling stands here.
//
// Three of the originals reach the CRT through a `rep movs`/`rep stos` and one
// through a run whose length is not known until run time. Spelled as a loop or
// handed to a builtin those become memcpy and memset, which the original does
// not call, so they are written as the instruction it runs -- the
// same way src/game/frontend/legacy/renderslots.cpp and src/game/world/spatial/regiongrid.cpp do it.
//
// The security cookie of 0x00852710 and 0x00852840 is not reproduced, for the
// reason src/game/net/legacy/paramtext.cpp gives: it is MSVC 7.1's /GS check, and
// with no cookie slot of our own to protect there is nothing for 0x007D6CB0 to
// compare.

namespace nfs::net {
void* Alloc_78af00(unsigned size);
}  // namespace nfs::net

namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str

namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time

namespace nfs::net {
}  // namespace nfs::net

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

// `rep stosl` followed by the `rep stosb` tail, the pair the originals run.
// The two statements share the updated edi, which is why the tail lands where
// the dwords stopped.
inline void FillBytesZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned dwords = count >> 2;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
    unsigned tail = count & 3u;
    __asm__ volatile("rep stosb"
                     : "+D"(cursor), "+c"(tail)
                     : "a"(0u)
                     : "memory");
}

inline void FillDwordsZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned dwords = count;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
}

inline void MoveDwords(void* destination, const void* source, unsigned count) {
    void* cursor = destination;
    const void* from = source;
    unsigned dwords = count;
    __asm__ volatile("rep movsl"
                     : "+D"(cursor), "+S"(from), "+c"(dwords)
                     :
                     : "memory");
}

inline void MoveBytes(void* destination, const void* source, unsigned count) {
    void* cursor = destination;
    const void* from = source;
    unsigned dwords = count >> 2;
    __asm__ volatile("rep movsl"
                     : "+D"(cursor), "+S"(from), "+c"(dwords)
                     :
                     : "memory");
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsb"
                     : "+D"(cursor), "+S"(from), "+c"(tail)
                     :
                     : "memory");
}

constexpr auto MakeCipherCrcTable() {
    constexpr unsigned kReflectedCrc32Polynomial = 0xedb88320u;
    std::array<unsigned, 256> table{};
    for (unsigned index = 0; index < table.size(); ++index) {
        unsigned word = index;
        for (unsigned bit = 0; bit < 8; ++bit) {
            word = (word >> 1) ^ ((word & 1u) ? kReflectedCrc32Polynomial : 0u);
        }
        table[index] = word;
    }
    return table;
}

constexpr auto kCipherCrcTable = MakeCipherCrcTable();
// The final CRC word includes the byte that the old data map named separately.
static_assert(kCipherCrcTable.back() == 0x2d02ef8du);
constexpr char kCipherSeed[] = "hello world";

inline unsigned CrcWord(unsigned index) {
    return kCipherCrcTable[index];
}

const char* CipherSeed() {
    return ::nfs::Opaque(kCipherSeed);
}

// The negation the originals write as `neg eax`, which wraps on 0x80000000
// where the language's own `-key` does not.
inline int Magnitude(int key) {
    return static_cast<int>(key < 0 ? 0u - static_cast<unsigned>(key)
                                    : static_cast<unsigned>(key));
}

}  // namespace

// ------------------------------------------------------------- endpoints --

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00851950. Hand back a zeroed record of 0x2F0 bytes, seeding the global at
// 0x009C3D00 with the tick count the first time anything asks. The three
// stores after the fill are the original's and write zero over zero; they stay
// because the instructions are there.
void* Alloc_851950() {
    if (Global<unsigned>(NFS_AT(bss_009C3D00)) == 0u) {
        Global<unsigned>(NFS_AT(bss_009C3D00)) = ::nfs::time::TickCount();
    }
    void* const record = memory::AllocateNetworkBlock(0x2f0u);
    if (record != nullptr) {
        FillDwordsZero(record, 0xbcu);
        At<unsigned>(record, 0x00) = 0u;
        At<unsigned>(record, 0x5c) = 0u;
        At<unsigned short>(record, 0x8e) = 0u;
    }
    return record;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x008519A0. Take the record apart and give it back. Unlike the reset below
// it clears no field on the way out -- the record itself is gone.
void Destroy_8519a0(void* record) {
    void* const socket = At<void*>(record, 0x00);
    if (socket != nullptr) {
        TransportStream::Destroy(socket);
    }
    void* const inbound = At<void*>(record, 0x7c);
    if (inbound != nullptr) {
        ::nfs::memory::HeapFree(inbound);
    }
    void* const outbound = At<void*>(record, 0x70);
    if (outbound != nullptr) {
        ::nfs::memory::HeapFree(outbound);
    }
    ::nfs::memory::HeapFree(record);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x008519E0. One field of the record named by a four character tag. The
// answer of the last arm is the original's: a tag nobody knows answers zero,
// and so does 'ibuf' with no buffer allocated.
//
// Two of the arms narrow: 'port' is a sixteen bit field byte swapped and
// zero extended, 'secu' a sixteen bit field sign extended.
int Query_8519e0(void* record, unsigned tag) {
    if (tag == 0x706f7274u) {  // 'port'
        return NetworkWordOrder::Reverse16(At<unsigned short>(record,
                                                                       0x06));
    }
    if (tag == 0x61646472u) {  // 'addr'
        return static_cast<int>(NetworkWordOrder::Reverse32(
            At<unsigned>(record, 0x08)));
    }
    if (tag == 0x6c616472u) {  // 'ladr'
        return At<int>(record, 0x14);
    }
    if (tag == 0x6c707274u) {  // 'lprt'
        return At<int>(record, 0x18);
    }
    if (tag == 0x6f627566u) {  // 'obuf'
        return At<int>(record, 0x64) - At<int>(record, 0x68);
    }
    if (tag == 0x69627566u) {  // 'ibuf'
        if (At<void*>(record, 0x7c) == nullptr) {
            return 0;
        }
        return At<int>(record, 0x74) - At<int>(record, 0x78);
    }
    if (tag == 0x73746174u) {  // 'stat'
        return At<int>(record, 0x5c);
    }
    if (tag == 0x73656375u) {  // 'secu'
        return At<short>(record, 0x8c);
    }
    if (tag == 0x63727970u) {  // 'cryp'
        return At<int>(record, 0xe4);
    }
    return 0;
}

// 0x00851AA0, and 0x00851B90 which is the same twenty instructions again.
// Close the socket, drop the outbound buffer, put the state word back to four
// and answer zero. Both slots are cleared, which is what makes this a reset
// and not the destructor above.
int Reset_851aa0(void* record) {
    void* const socket = At<void*>(record, 0x00);
    if (socket != nullptr) {
        TransportStream::Destroy(socket);
        At<void*>(record, 0x00) = nullptr;
    }
    void* const outbound = At<void*>(record, 0x70);
    if (outbound != nullptr) {
        ::nfs::memory::HeapFree(outbound);
        At<void*>(record, 0x70) = nullptr;
    }
    At<int>(record, 0x5c) = 4;
    return 0;
}

// 0x00851BD0. Write the word at +0x8C as one when the mode is exactly one,
// and answer with the same nought or one -- `sete` leaves it in eax.
int SetSecure_851bd0(void* record, int mode) {
    const int answer = mode == 1 ? 1 : 0;
    At<unsigned short>(record, 0x8c) = static_cast<unsigned short>(answer);
    return answer;
}

// 0x00851BF0. Take a key of exactly 0x54 bytes into the record at +0x90 and
// raise the word at +0x8E; anything else clears the word and hands the block
// at +0xE4 to 0x0085A9D0 with a null. The original's first test of the size
// against zero is subsumed by the test against 0x54 and is not written twice.
void StoreKey_851bf0(void* record, const void* key, int size) {
    if (key != nullptr && size == 0x54) {
        At<unsigned short>(record, 0x8e) = 1u;
        MoveDwords(&At<unsigned char>(record, 0x90), key, 0x15u);
        return;
    }
    At<unsigned short>(record, 0x8e) = 0u;
    StreamCipherPair::Initialize(
        &At<unsigned char>(record, 0xe4), nullptr);
}

// 0x00852400. Close the socket, but only from state three and only when
// neither buffer is still allocated. Every one of the four tests answers by
// leaving the record alone.
void CloseIfIdle_852400(void* record) {
    if (At<int>(record, 0x5c) != 3) {
        return;
    }
    if (At<void*>(record, 0x70) != nullptr) {
        return;
    }
    if (At<void*>(record, 0x7c) != nullptr) {
        return;
    }
    void* const socket = At<void*>(record, 0x00);
    if (socket == nullptr) {
        return;
    }
    TransportStream::Destroy(socket);
    At<void*>(record, 0x00) = nullptr;
}

// 0x008522D0. Read the head of the record's inbound datagram: two big endian
// words out of the first eight bytes and the payload behind them, answering
// with the payload's length or -1.
//
// The datagram is ready when the buffer exists and the two counters at +0x74
// and +0x78 agree; when it is not, 0x00851C50 is asked to fill it -- but only
// if somebody wants an answer at all, which is what the three tests against
// null are for. All three null means the call is a poll and gets -1.
//
// The two words are assembled a byte at a time, high byte first, so they are
// the network order of the four bytes and not what a dword read would give.
// The payload is the twelve bytes after them; it is terminated in place, and
// an empty one is answered with the game's own empty string at 0x00890978.
int ReadHead_8522d0(void* record, unsigned* first, unsigned* second,
                    const char** body) {
    unsigned char* buffer = At<unsigned char*>(record, 0x7c);
    int filled = 0;
    bool ready = false;
    if (buffer != nullptr) {
        filled = At<int>(record, 0x74);
        ready = At<int>(record, 0x78) == filled;
    }
    if (!ready) {
        if (first == nullptr && second == nullptr && body == nullptr) {
            return -1;
        }
        // Ours now (Pump_851c50 in src/game/net/legacy/edstreampump.cpp) -- CodeAt,
        // not OriginalAt. It answers nothing: none of its three callers in the
        // image reads eax after the call, and the epilogue sets it to nothing.
        ::nfs::Named<void(void*)>(&::nfs::net::Pump_851c50)(record);
        if (At<void*>(record, 0x7c) == nullptr) {
            return -1;
        }
        filled = At<int>(record, 0x74);
        if (At<int>(record, 0x78) != filled) {
            return -1;
        }
    }

    buffer = At<unsigned char*>(record, 0x7c);
    const int length = filled - 12;
    char* payload = reinterpret_cast<char*>(buffer + 0xc);
    if (length >= 1) {
        payload[length] = '\0';
    } else {
        payload = reinterpret_cast<char*>(NFS_AT(sharedZeroSentinel));
    }

    if (first != nullptr) {
        *first = (static_cast<unsigned>(buffer[0]) << 24) |
                 (static_cast<unsigned>(buffer[1]) << 16) |
                 (static_cast<unsigned>(buffer[2]) << 8) |
                 static_cast<unsigned>(buffer[3]);
    }
    if (second != nullptr) {
        *second = (static_cast<unsigned>(buffer[4]) << 24) |
                  (static_cast<unsigned>(buffer[5]) << 16) |
                  (static_cast<unsigned>(buffer[6]) << 8) |
                  static_cast<unsigned>(buffer[7]);
    }
    if (body != nullptr) {
        *body = payload;
    }
    return length;
}

// 0x00852390. The same read with the payload copied out into the caller's own
// room and the buffer released. The copy is bounded by whichever of the room
// and the payload is smaller -- a signed comparison, so a negative room copies
// the wrong way round exactly as the original does. The buffer goes back even
// when there is nowhere to copy it to.
int TakeBody_852390(void* record, unsigned* first, unsigned* second, void* room,
                    int capacity) {
    const int length = ReadHead_8522d0(record, first, second, nullptr);
    if (length < 0) {
        return length;
    }
    int count = capacity;
    if (count > length) {
        count = length;
    }
    if (room != nullptr) {
        MoveBytes(room, At<unsigned char*>(record, 0x7c) + 0xc,
                  static_cast<unsigned>(count));
    }
    ::nfs::memory::HeapFree(At<void*>(record, 0x7c));
    At<void*>(record, 0x7c) = nullptr;
    return length;
}

// ---------------------------------------------------------------- cipher --

// 0x00852570. Stir a 0x108 byte state with a key: 0x100 bytes of permutation,
// the walk position at +0x100 and the CRC accumulator at +0x104.
//
// Three things about it. A key length below zero means the key is a string and
// its length is measured here. A round count at or above zero rebuilds the
// permutation from the identity first; below zero it keeps whatever is there
// and only stirs, which is how the shared state at 0x009C3D08 is kept across
// calls. Either way the number of steps is the magnitude of the count times
// 0x100.
//
// The one-time arm at the top seeds that shared state from a fixed string;
// 0x009C3E10 is the flag that it has been done. The original writes the flag
// before the recursive call, which is what keeps the recursion one level deep.
//
// The carry between steps is the low byte of the accumulator as it stood at
// the end of the previous step -- MSVC left it in ecx and read it again at the
// top of the loop; it is zero on the first step.
void Shuffle_852570(unsigned char* state, const char* key, int keylen,
                    int rounds) {
    if (NFS_OBJ(bss_009C3E10) == 0u) {
        NFS_OBJ(bss_009C3E10) = 1u;
        Shuffle_852570(::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C3D08)),
                       CipherSeed(), -1, 10);
    }

    int magnitude = rounds;
    if (rounds >= 0) {
        for (int slot = 0; slot < 0x100; ++slot) {
            state[slot] = static_cast<unsigned char>(slot);
        }
        state[0x100] = 0u;
        *reinterpret_cast<unsigned*>(state + 0x104) = 0u;
    } else {
        magnitude = -rounds;
    }

    int length = keylen;
    if (length < 0) {
        if (key[0] == '\0') {
            return;
        }
        // Read through a volatile pointer: written plainly this run is
        // recognised as strlen and turns into a call to it, where the
        // original makes none.
        const volatile char* const probe = key;
        int measured = 0;
        do {
            ++measured;
        } while (probe[measured] != '\0');
        length = measured;
    }
    if (length <= 0) {
        return;
    }

    const int steps = magnitude << 8;
    if (steps <= 0) {
        return;
    }
    unsigned accumulator = 0u;
    unsigned carry = 0u;
    for (int step = 0; step < steps; ++step) {
        const unsigned index =
            static_cast<unsigned char>(key[step % length]) ^ carry;
        const unsigned mixed = (accumulator >> 8) ^ CrcWord(index);
        const unsigned slot = static_cast<unsigned>(step) & 0xffu;
        const unsigned taken = state[slot];
        accumulator = (mixed >> 8) ^ CrcWord((mixed & 0xffu) ^ taken);
        carry = accumulator & 0xffu;
        state[slot] = state[carry];
        state[carry] = static_cast<unsigned char>(taken);
    }
}

// 0x00852670. Run the state over a run of bytes, exclusive-oring each with the
// byte the walk lands on. The walk position at +0x100 and the accumulator at
// +0x104 are written back whatever the count was, the original's zero count
// included.
void Crypt_852670(unsigned char* state, unsigned char* buffer, int count) {
    unsigned index = state[0x100];
    unsigned accumulator = *reinterpret_cast<unsigned*>(state + 0x104);
    unsigned char* cursor = buffer;
    for (int left = count; left > 0; --left) {
        const unsigned folded = state[index] ^ (accumulator & 0xffu);
        accumulator = (accumulator >> 8) ^ CrcWord(folded);
        index = (index + 1u) & 0xffu;
        const unsigned here = state[index];
        const unsigned there = accumulator & 0xffu;
        const unsigned other = state[there];
        state[index] = static_cast<unsigned char>(other);
        state[there] = static_cast<unsigned char>(here);
        *cursor ^= state[(here - other) & 0xffu];
        ++cursor;
    }
    *reinterpret_cast<unsigned*>(state + 0x104) = accumulator;
    state[0x100] = static_cast<unsigned char>(index);
}

// 0x00852710. Write `size` characters of printable text: each one is a source
// character, or a generated one when the source has run out, shifted by a byte
// of key stream into the 0x60 wide window that starts at a blank.
//
// The state is built three times over. A private one out of the caller's key
// drives the shift; the shared state at 0x009C3D08 is stirred by the same key
// with the sign of the round count flipped, and then again by a fixed string,
// which is what feeds the generator. The order matters and is the original's.
//
// Two stack bytes carry across the loop. The generator's byte is never
// initialised -- it keeps the last character written into it, and the stream
// exclusive-ors over that. The shift byte starts at zero.
//
// A source character outside 0x20..0x7E becomes 0x7F, and so does the byte
// after the source's terminator; from there on the source pointer is null and
// the generator takes over.
int Encode_852710(char* text, int size, const char* source, const char* key,
                  int keylen, int rounds) {
    unsigned char state[0x108];
    // The original leaves this slot alone; the empty asm is how that is said
    // without GCC reading it as a mistake.
    unsigned char pick;
    __asm__("" : "=m"(pick));
    unsigned char shift = 0u;

    Shuffle_852570(state, key, keylen, rounds);
    Shuffle_852570(::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C3D08)), key, keylen,
                   -rounds);
    Shuffle_852570(::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C3D08)),
                   ::nfs::OpaqueAt<const char>(NFS_AT(rdata_008C747C)), -1, -1);

    char* cursor = text;
    const char* from = source;
    int tail = size;
    if (size > 1) {
        tail = 1;
        int left = size - 1;
        do {
            unsigned char letter;
            if (from == nullptr) {
                Crypt_852670(::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C3D08)), &pick,
                             1);
                letter = static_cast<unsigned char>((pick & 0x3fu) + 0x20u);
                pick = letter;
            } else {
                letter = static_cast<unsigned char>(*from);
                ++from;
                pick = letter;
                if (letter == 0u) {
                    from = nullptr;
                }
            }
            if (letter < 0x20u || letter >= 0x7fu) {
                letter = 0x7fu;
                pick = 0x7fu;
            }
            Crypt_852670(state, &shift, 1);
            const int offset = static_cast<int>(shift) % 0x60;
            const int wrapped =
                (offset + static_cast<int>(letter) + 0x40) % 0x60;
            *cursor = static_cast<char>(wrapped + 0x20);
            ++cursor;
            --left;
        } while (left != 0);
    }
    if (tail > 0) {
        *cursor = '\0';
    }
    return 0;
}

// 0x00852840. The other direction, and the shorter one: only the private state
// is built, the shift is subtracted instead of added, and a character that
// comes back out as 0x7F stops the walk without being kept.
//
// The source's own terminator stops it too, and the terminator of the answer
// is written whenever fewer characters than the size were consumed.
int Decode_852840(char* text, int size, const char* source, const char* key,
                  int keylen, int rounds) {
    unsigned char state[0x108];
    unsigned char shift = 0u;

    Shuffle_852570(state, key, keylen, rounds);

    char* cursor = text;
    int taken = 0;
    const int limit = size - 1;
    if (limit > 0) {
        do {
            const unsigned char letter =
                static_cast<unsigned char>(source[taken]);
            ++taken;
            if (letter == 0u) {
                break;
            }
            Crypt_852670(state, &shift, 1);
            const int offset = static_cast<int>(shift) % 0x60;
            const int wrapped =
                (static_cast<int>(letter) - offset + 0x40) % 0x60;
            const unsigned char answer =
                static_cast<unsigned char>(wrapped + 0x20);
            *cursor = static_cast<char>(answer);
            if (answer == 0x7fu) {
                break;
            }
            ++cursor;
        } while (taken < limit);
    }
    if (taken < size) {
        *cursor = '\0';
    }
    return 0;
}

// ------------------------------------------------------------ hash table --

// 0x008530F0. Build a table: the header of 0x24 bytes zeroed, a bucket array
// of at least sixteen slots zeroed behind it, the callback slot at +0x20 set
// to 0x0084C110 and one block of records grown onto the free list.
//
// Neither allocation is checked, which is the original's own doing. The tail
// of the bucket fill is always empty -- the length is a multiple of four --
// but the instruction is there and so is the call that spells it.
NetworkNameTable* NetworkNameTable::Create(int records, int buckets) {
    const int wanted = records < 1 ? 1 : records;
    const int modulus = buckets < 0x10 ? 0x10 : buckets;
    auto* const table = static_cast<NetworkNameTable*>(net::Alloc_78af00(0x24u));
    table->liveCount = 0u;
    table->popCursor = 0;
    table->walkCursor = 0;
    table->iteratorNode = nullptr;
    table->modulus = 0;
    table->buckets = nullptr;
    table->blocks = nullptr;
    table->freeList = nullptr;
    table->compare = nullptr;
    table->modulus = modulus;
    void* const array = net::Alloc_78af00(static_cast<unsigned>(modulus) * 4u);
    const unsigned bytes = static_cast<unsigned>(table->modulus) * 4u;
    table->buckets = static_cast<Node* volatile*>(array);
    FillBytesZero(array, bytes);
    table->compare = &::nfs::net::ProtocolAscii::CompareNameClasses;
    if (wanted > 0) Grow(table, wanted);
    return table;
}


// 0x00852C90. Put one more block of twelve byte records on the table: one
// record over the count asked for, because the first twelve bytes of the block
// are the link that keeps the blocks themselves in a list at +0x18. The rest go
// on the free list at +0x1C. The answer is the count that fitted, or -1.
int NetworkNameTable::GrowBorrowed(const volatile unsigned* cells) {
    const int requested = static_cast<int>(cells[1]);
    const unsigned wanted = static_cast<unsigned>(requested < 1 ? 1 : requested) + 1u;
    const unsigned bytes = wanted * 12u;
    auto* const block = static_cast<Node*>(net::Alloc_78af00(bytes));
    if (block == nullptr) return -1;
    // Native852CBA samples the table cell only after allocation succeeds.
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    block->next = table->blocks;
    table->blocks = block;
    unsigned cursor = reinterpret_cast<unsigned>(block) + 12u;
    const unsigned end = reinterpret_cast<unsigned>(block) + bytes;
    while (cursor != end) {
        auto* const node = reinterpret_cast<Node*>(cursor);
        node->next = table->freeList;
        table->freeList = node;
        cursor += 12u;
    }
    return static_cast<int>(wanted - 1u);
}
int NetworkNameTable::Grow([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] int count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::GrowBorrowed) : "memory", "cc");
}


// 0x00852C40. Empty the table: every chain goes onto the free list, bucket by
// bucket, and the live count is cleared before anything else. The modulus is
// read again after each bucket, which is what the answer is.
int NetworkNameTable::Clear(NetworkNameTable* table) {
    int modulus = table->modulus;
    table->liveCount = 0u;
    for (int bucket = 0; bucket < modulus; ++bucket) {
        Node* record = table->buckets[bucket];
        while (record != nullptr) {
            Node* const next = record->next;
            table->buckets[bucket] = next;
            record->next = table->freeList;
            table->freeList = record;
            record = table->buckets[bucket];
        }
        modulus = table->modulus;
    }
    return modulus;
}


// 0x00852BF0. Give the whole table back: every block on the list at +0x18,
// then the bucket array at +0x14, then the header.
void NetworkNameTable::Destroy(NetworkNameTable* table) {
    while (table->blocks != nullptr) {
        Node* const block = table->blocks;
        table->blocks = block->next;
        ::nfs::memory::HeapFree(block);
    }
    ::nfs::memory::HeapFree(const_cast<Node**>(table->buckets));
    ::nfs::memory::HeapFree(table);
}


// 0x00852DA0. The original samples the value after the optional grow call.
int NetworkNameTable::InsertBorrowed(const volatile unsigned* cells) {
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    const char* const name = reinterpret_cast<const char*>(cells[1]);
    const int bucket = NetworkNameTable::NameBucket(table, name);
    if (table->freeList == nullptr) {
        const int expanded = static_cast<int>(table->liveCount * 3u + 10u);
        if (Grow(table, expanded / 2) <= 0) return -1;
    }

    Node* const node = table->freeList;
    Node* const next = node->next;
    const unsigned value = cells[2];
    table->freeList = next;
    node->name = name;
    node->value = value;
    node->next = table->buckets[bucket];
    table->buckets[bucket] = node;
    table->liveCount = table->liveCount + 1u;
    return 1;
}
int NetworkNameTable::Insert([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] const char* name, [[maybe_unused]] unsigned value) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::InsertBorrowed) : "memory", "cc");
}

// 0x00852F20: cdecl (table, signed key, value), plain RET, 1/-1 in EAX.
// Keep the value's stack-cell read after optional growth, as at 0x00852F65.
int NetworkNameTable::InsertIntegerBorrowed(const volatile unsigned* cells) {
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    const int key = static_cast<int>(cells[1]);
    const int bucket = IntegerBucket(table, key);
    if (table->freeList == nullptr) {
        const int expanded = static_cast<int>(table->liveCount * 3u + 10u);
        if (Grow(table, expanded / 2) <= 0) return -1;
    }
    auto* const node = reinterpret_cast<IntegerNode*>(table->freeList);
    IntegerNode* const next = node->next;
    const unsigned value = cells[2];
    table->freeList = reinterpret_cast<Node*>(next);
    node->key = key;
    node->value = value;
    node->next = reinterpret_cast<IntegerNode*>(table->buckets[bucket]);
    table->buckets[bucket] = reinterpret_cast<Node*>(node);
    table->liveCount = table->liveCount + 1u;
    return 1;
}
int NetworkNameTable::InsertInteger([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] int key, [[maybe_unused]] unsigned value) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::InsertIntegerBorrowed) : "memory", "cc");
}

// 0x00852F90. Overwrite the value of the record with this key and answer what
// was there; zero when there is no such record. A record holding zero and no
// record at all answer alike, which is the original's own ambiguity.
unsigned NetworkNameTable::ReplaceIntegerBorrowed(const volatile unsigned* cells) {
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    const int key = static_cast<int>(cells[1]);
    const int bucket = IntegerBucket(table, key);
    auto* node = reinterpret_cast<IntegerNode*>(table->buckets[bucket]);
    while (node != nullptr) {
        if (node->key == key) {
            const unsigned value = cells[2];
            const unsigned previous = node->value;
            node->value = value;
            return previous;
        }
        node = node->next;
    }
    return 0u;
}
unsigned NetworkNameTable::ReplaceInteger([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] int key, [[maybe_unused]] unsigned value) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::ReplaceIntegerBorrowed) : "memory", "cc");
}


// 0x00852CF0. Take any one record out and answer its value: the cursor at
// +0x04 walks the buckets round until it finds a chain, and the head of that
// chain goes back on the free list. An empty table answers zero.
unsigned NetworkNameTable::PopAny(NetworkNameTable* table) {
    if (table->liveCount == 0u) return 0u;
    Node* volatile* const buckets = table->buckets;
    int bucket = table->popCursor;
    if (buckets[bucket] == nullptr) {
        const int modulus = table->modulus;
        do {
            int dividend = static_cast<int>(static_cast<unsigned>(table->popCursor) + 1u);
            asm volatile("cdq\n\tidivl %[modulus]"
                : "+&a"(dividend), "=&d"(bucket)
                : [modulus] "rm"(modulus) : "cc");
            table->popCursor = bucket;
        } while (table->buckets[bucket] == nullptr);
    }
    bucket = table->popCursor;
    Node* const node = buckets[bucket];
    buckets[bucket] = node->next;
    node->next = table->freeList;
    const unsigned count = table->liveCount - 1u;
    table->freeList = node;
    table->liveCount = count;
    return node->value;
}


// 0x00853070. Put the second cursor -- the bucket index at +0x08 and the
// record at +0x0C -- back to the start. The answer is the table, which is what
// eax still holds.
NetworkNameTable* NetworkNameTable::Rewind(NetworkNameTable* table) {
    table->walkCursor = 0;
    table->iteratorNode = nullptr;
    return table;
}

// 0x00853080. One step of that walk: answer the next record's value and, when
// asked, its key. A walk standing on a record steps along its chain; a walk
// between chains runs the bucket index up to the next chain that is not empty
// and stops at the modulus, where the answer is zero.
unsigned NetworkNameTable::NextBorrowed(const volatile unsigned* cells) {
    auto* const table = reinterpret_cast<NetworkNameTable*>(cells[0]);
    if (table->iteratorNode == nullptr) {
        const int modulus = table->modulus;
        int bucket = table->walkCursor;
        if (bucket < modulus) {
            Node* volatile* const buckets = table->buckets;
            do {
                bucket = table->walkCursor;
                if (buckets[bucket] != nullptr) break;
                bucket = static_cast<int>(static_cast<unsigned>(bucket) + 1u);
                table->walkCursor = bucket;
            } while (bucket < table->modulus);
        }
        bucket = table->walkCursor;
        if (bucket >= modulus) return 0u;
        Node* const head = table->buckets[bucket];
        table->iteratorNode = head;
        table->walkCursor = static_cast<int>(static_cast<unsigned>(bucket) + 1u);
    }
    Node* const node = table->iteratorNode;
    table->iteratorNode = node->next;
    int* const key = reinterpret_cast<int*>(cells[1]);
    if (key != nullptr) {
        // Key is a raw word: integer key or the unowned name pointer bits.
        *key = reinterpret_cast<const IntegerNode*>(node)->key;
    }
    return node->value;
}


unsigned NetworkNameTable::Next([[maybe_unused]] NetworkNameTable* table,
        [[maybe_unused]] int* key) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkNameTable::NextBorrowed) : "memory", "cc");
}

// -------------------------------------------------------------- posting ---

// 0x00853510. Look one name up in the config, fold the answer into a bit mask
// through 0x0083AD80 and post it to the dispatcher at 0x008405D0 under the
// tag 'chat'. The six-word dispatch returns its physical EAX; the native
// lookup's two older stack words are not dispatch arguments.
int PostChat_853510(void* target, void* config) {
    char* const found = const_cast<char*>(::nfs::net::ParameterLookup::Find(
        static_cast<const char*>(config),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7100, 0xc))));
    const unsigned mask = ParameterValueReader::ParseFlagMask(found, 0u);
    return __builtin_bit_cast(int, SessionRequestQueue::Dispatch(
        static_cast<SessionRequestQueue*>(target), 0u, 1, 0x63686174u, mask,
        reinterpret_cast<unsigned>(config)));
}

// 0x00853990. Six numbers out of the config into the record at +0x20A0, each
// one parsed by 0x0083ABC0 with the field's old value as the fallback, the
// flag at +0x209C raised and a 'stat' message posted. The names are the
// game's: "UIL", "UIR", "UIG", "GIP", "GCR", "GCM", in that order.
//
// As in PostChat, the dispatch consumes six words. The preceding parse's
// two leftover words are private caller scratch, not extra formal arguments.
int PostStat_853990(void* record, void* config, int extra) {
    At<int>(record, 0x209c) = 1;

    int previous = At<int>(record, 0x20a0);
    At<int>(record, 0x20a0) = str::ParseInt(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(
            static_cast<const char*>(config),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x24)))),
        previous);

    previous = At<int>(record, 0x20a4);
    At<int>(record, 0x20a4) = str::ParseInt(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(
            static_cast<const char*>(config),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x20)))),
        previous);

    previous = At<int>(record, 0x20a8);
    At<int>(record, 0x20a8) = str::ParseInt(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(
            static_cast<const char*>(config),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x1c)))),
        previous);

    previous = At<int>(record, 0x20ac);
    At<int>(record, 0x20ac) = str::ParseInt(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(
            static_cast<const char*>(config),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x18)))),
        previous);

    previous = At<int>(record, 0x20b0);
    At<int>(record, 0x20b0) = str::ParseInt(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(
            static_cast<const char*>(config),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x14)))),
        previous);

    const int last = At<int>(record, 0x20b4);
    char* const found = const_cast<char*>(::nfs::net::ParameterLookup::Find(
        static_cast<const char*>(config),
        reinterpret_cast<const char*>(NFS_AT(rdata_008C747C, 0x10))));
    At<int>(record, 0x20b4) = str::ParseInt(found, last);

    return __builtin_bit_cast(int, SessionRequestQueue::Dispatch(
        static_cast<SessionRequestQueue*>(record), 0u, 4, 0x73746174u,
        static_cast<unsigned>(extra), reinterpret_cast<unsigned>(config)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00851950, nfs::net::Alloc_851950);
NFS_DIAGNOSTIC_CODE(0x00851950, nfs::net::Alloc_851950);
NFS_BIND_CODE(0x008519a0, nfs::net::Destroy_8519a0);
NFS_DIAGNOSTIC_CODE(0x008519a0, nfs::net::Destroy_8519a0);
NFS_BIND_CODE(0x008519e0, nfs::net::Query_8519e0);
NFS_DIAGNOSTIC_CODE(0x008519e0, nfs::net::Query_8519e0);
NFS_BIND_CODE(0x00851aa0, nfs::net::Reset_851aa0);
NFS_DIAGNOSTIC_CODE(0x00851aa0, nfs::net::Reset_851aa0);
NFS_BIND_CODE(0x00851b90, nfs::net::Reset_851aa0);
NFS_DIAGNOSTIC_CODE(0x00851b90, nfs::net::Reset_851aa0);
NFS_BIND_CODE(0x00851bd0, nfs::net::SetSecure_851bd0);
NFS_DIAGNOSTIC_CODE(0x00851bd0, nfs::net::SetSecure_851bd0);
NFS_BIND_CODE(0x00851bf0, nfs::net::StoreKey_851bf0);
NFS_DIAGNOSTIC_CODE(0x00851bf0, nfs::net::StoreKey_851bf0);
NFS_BIND_CODE(0x008522d0, nfs::net::ReadHead_8522d0);
NFS_DIAGNOSTIC_CODE(0x008522d0, nfs::net::ReadHead_8522d0);
NFS_BIND_CODE(0x00852390, nfs::net::TakeBody_852390);
NFS_DIAGNOSTIC_CODE(0x00852390, nfs::net::TakeBody_852390);
NFS_BIND_CODE(0x00852400, nfs::net::CloseIfIdle_852400);
NFS_DIAGNOSTIC_CODE(0x00852400, nfs::net::CloseIfIdle_852400);
NFS_BIND_CODE(0x00852570, nfs::net::Shuffle_852570);
NFS_DIAGNOSTIC_CODE(0x00852570, nfs::net::Shuffle_852570);
NFS_BIND_CODE(0x00852670, nfs::net::Crypt_852670);
NFS_DIAGNOSTIC_CODE(0x00852670, nfs::net::Crypt_852670);
NFS_BIND_CODE(0x00852710, nfs::net::Encode_852710);
NFS_DIAGNOSTIC_CODE(0x00852710, nfs::net::Encode_852710);
NFS_BIND_CODE(0x00852840, nfs::net::Decode_852840);
NFS_DIAGNOSTIC_CODE(0x00852840, nfs::net::Decode_852840);
NFS_BIND_CODE(0x00852bf0, nfs::net::NetworkNameTable::Destroy);
NFS_DIAGNOSTIC_CODE(0x00852bf0, nfs::net::NetworkNameTable::Destroy);
NFS_BIND_CODE(0x00852c40, nfs::net::NetworkNameTable::Clear);
NFS_DIAGNOSTIC_CODE(0x00852c40, nfs::net::NetworkNameTable::Clear);
NFS_BIND_CODE(0x00852c90, nfs::net::NetworkNameTable::Grow);
NFS_DIAGNOSTIC_CODE(0x00852c90, nfs::net::NetworkNameTable::Grow);
NFS_BIND_CODE(0x00852cf0, nfs::net::NetworkNameTable::PopAny);
NFS_DIAGNOSTIC_CODE(0x00852cf0, nfs::net::NetworkNameTable::PopAny);
NFS_BIND_CODE(0x00852da0, nfs::net::NetworkNameTable::Insert);
NFS_DIAGNOSTIC_CODE(0x00852da0, nfs::net::NetworkNameTable::Insert);
NFS_BIND_CODE(0x00852f20, nfs::net::NetworkNameTable::InsertInteger);
NFS_DIAGNOSTIC_CODE(0x00852f20, nfs::net::NetworkNameTable::InsertInteger);
NFS_BIND_CODE(0x00852f90, nfs::net::NetworkNameTable::ReplaceInteger);
NFS_DIAGNOSTIC_CODE(0x00852f90, nfs::net::NetworkNameTable::ReplaceInteger);
NFS_BIND_CODE(0x00853070, nfs::net::NetworkNameTable::Rewind);
NFS_DIAGNOSTIC_CODE(0x00853070, nfs::net::NetworkNameTable::Rewind);
NFS_BIND_CODE(0x00853080, nfs::net::NetworkNameTable::Next);
NFS_DIAGNOSTIC_CODE(0x00853080, nfs::net::NetworkNameTable::Next);
NFS_BIND_CODE(0x008530f0, nfs::net::NetworkNameTable::Create);
NFS_DIAGNOSTIC_CODE(0x008530f0, nfs::net::NetworkNameTable::Create);
NFS_BIND_CODE(0x00853510, nfs::net::PostChat_853510);
NFS_DIAGNOSTIC_CODE(0x00853510, nfs::net::PostChat_853510);
NFS_BIND_CODE(0x00853990, nfs::net::PostStat_853990);
NFS_DIAGNOSTIC_CODE(0x00853990, nfs::net::PostStat_853990);
