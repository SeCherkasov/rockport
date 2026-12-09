#include "game/net/transport/stream_cipher_state.h"
#include "game/net/transport/transport_stream.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/address_lookup_record.h"
#include "game/string/numbers/integer_parser.h"
#include "game/memory/allocation/network_heap.h"
#include "game/memory/allocation/heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::net {


struct __attribute__((may_alias)) TransportResetArguments {
    void* volatile connection;
    volatile int wantedStore;
};
struct __attribute__((may_alias)) TransportOpenArguments {
    void* volatile connection;
    volatile int wantedStore;
    const char* volatile target;
    volatile unsigned address;
    volatile int port;
};
static_assert(sizeof(TransportResetArguments) == 8);
static_assert(offsetof(TransportResetArguments, wantedStore) == 4);
static_assert(sizeof(TransportOpenArguments) == 20);
static_assert(offsetof(TransportOpenArguments, target) == 8);
static_assert(offsetof(TransportOpenArguments, address) == 12);
static_assert(offsetof(TransportOpenArguments, port) == 16);

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

void ClearWords(void* start, unsigned words) {
    void* cursor = start;
    unsigned left = words;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(left)
                     : "a"(0u)
                     : "memory");
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline const unsigned char* Bytes(const void* base, unsigned offset) {
    return static_cast<const unsigned char*>(base) + offset;
}

// A two-byte store through a byte copy, for the same reason StoreWord exists:
// the word at +0x108 and the two bytes at +0x10A and +0x10B are the same four
// bytes reached through different types, and an access through a type would
// let the compiler decide the two cannot touch each other.
inline void StoreHalf(void* base, unsigned offset, unsigned short value) {
    __builtin_memcpy(Bytes(base, offset), &value, sizeof value);
}

// The four bytes at `offset`, high byte first -- what the original builds with
// a pair of partial-register loads and two shifts.
inline unsigned NetworkAddress(const void* base, unsigned offset) {
    const unsigned char* const raw = Bytes(base, offset);
    return (static_cast<unsigned>(raw[0]) << 24) |
           (static_cast<unsigned>(raw[1]) << 16) |
           (static_cast<unsigned>(raw[2]) << 8) | static_cast<unsigned>(raw[3]);
}

}  // namespace

// Native858780: cdecl2/full int; only the public argument record is borrowed.
int TransportStream::ResetStore(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ResetStoreIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int TransportStream::ResetStoreIncoming(TransportResetArguments* arguments) {
    void* const session = arguments->connection;
    using ReleaseFn = void(void*);

    if (At<void*>(session, 0x00) != nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(At<void*>(session, 0x00)));
        At<void*>(session, 0x00) = nullptr;
    }
    if (At<void*>(session, 0x04) != nullptr) {
        void* held = At<void*>(session, 0x04);
        At<ReleaseFn*>(held, 0x0c)(held);
        At<void*>(session, 0x04) = nullptr;
    }

    // Native8587AB reads the original S8 after both release callbacks.
    const int wanted = arguments->wantedStore;
    At<volatile int>(session, 0x118) = 0;
    At<volatile int>(session, 0x11c) = 1;

    if (wanted == 0) {
        if (At<void*>(session, 0x120) != nullptr) {
            ::nfs::memory::HeapFree(At<void*>(session, 0x120));
            At<void*>(session, 0x120) = nullptr;
        }
    } else if (At<void*>(session, 0x120) == nullptr) {
        void* made = ::nfs::memory::AllocateNetworkBlock(0x88c0u);
        At<void*>(session, 0x120) = made;
        if (made != nullptr) {
            ClearWords(made, 0x2230u);
            StreamCipherState::StirEntropy(
                nullptr, 0,
                static_cast<unsigned char*>(At<void*>(session, 0x120)) + 0x86bc);
        }
    }

    void* store = At<void*>(session, 0x120);
    if (store != nullptr) {
        At<volatile int>(store, 0x81b4) = 0x10;
        unsigned index = 0;
        int bound;
        // Native858840 writes first, then reads the count before incrementing.
        do {
            At<volatile char>(store, 0x81b8u + index) =
                static_cast<char>(index + 0x30u);
            bound = At<volatile int>(store, 0x81b4);
            ++index;
        } while (static_cast<int>(index) < bound);
        At<volatile int>(store, 0x0000) = 0;
        At<volatile int>(store, 0x0004) = 0;
        At<volatile int>(store, 0x4008) = 0;
        At<volatile int>(store, 0x400c) = 0;
        At<volatile int>(store, 0x4010) = 0;
        At<volatile int>(store, 0x8018) = 0;
        At<volatile int>(store, 0x801c) = 0;
        At<volatile int>(store, 0x8024) = 0;
        At<volatile int>(store, 0x80a8) = 0;
        At<volatile int>(store, 0x812c) = 0;
    }

    if (wanted != 0 && store == nullptr) {
        return -8;
    }
    return 0;
}

// Native859B60: allocation and 0x49 DWORD clear, full pointer reply.
void* TransportStream::Create() {
    void* const block = ::nfs::memory::AllocateNetworkBlock(0x124u);
    if (block != nullptr) {
        ::nfs::FillWords(block, 0u, 0x49u);
    }
    return block;
}

// Native859B90: cdecl1/full reset reply, without freeing the connection.
int TransportStream::Clear(void* session) {
    return ResetStore(session, 0);
}

// Native859BA0: release the contents before freeing the held connection.
void TransportStream::Destroy(void* session) {
    ResetStore(session, 0);
    ::nfs::memory::HeapFree(session);
}

// Native859E40: the existing store pointer selects zero or one; always returns zero.
int TransportStream::Reset(void* session) {
    const int wanted = At<void*>(session, 0x120) != nullptr ? 1 : 0;
    ResetStore(session, wanted);
    return 0;
}

// Native859C90: cdecl5; public target/address/port cells remain caller storage.
int TransportStream::Open(void*, int, const char*, unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&OpenIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int TransportStream::OpenIncoming(TransportOpenArguments* arguments) {
    void* const record = arguments->connection;
    const int wantedStore = arguments->wantedStore;
    const int refused =
        ResetStore(record, wantedStore);
    if (refused != 0) {
        return refused;
    }

    void* const socket = SocketRecordPrefix::Open(2, 1, 0);
    At<void*>(record, 0x00) = socket;
    if (socket == nullptr) {
        return -9;
    }

    // Native859CCA captures S12 only after reset and socket creation.
    const char* target = arguments->target;
    StoreHalf(record, 0x108, 2);
    StoreHalf(record, 0x10a, 0);
    ::nfs::StoreWord(record, 0x10c, 0);
    ::nfs::StoreWord(record, 0x110, 0);
    ::nfs::StoreWord(record, 0x114, 0);

    if (target == nullptr) {
        target = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }

    // The secure flag picks the port the caller left open. 363 + 80 is 443.
    if (arguments->port <= 0) {
        const int secure =
            *reinterpret_cast<const int*>(Bytes(record, 0x120));
        // Native859D14 publishes the default into the actual fifth word.
        arguments->port = secure != 0 ? 0x16b + 0x50 : 0x50;
    }

    // The name, up to the colon, up to the end, or up to 255 characters --
    // whichever comes first. `taken` is left pointing at the character that
    // stopped it, and the port text is found from there.
    unsigned taken = 0;
    char letter = target[0];
    while (letter != 0) {
        if (letter == ':') {
            break;
        }
        if (taken >= 0xffu) {
            break;
        }
        Bytes(record, 0x08)[taken] = static_cast<unsigned char>(letter);
        letter = target[taken + 1];
        ++taken;
    }
    Bytes(record, 0x08)[taken] = 0;

    // 0x0083F890 reads a dotted quad out of the name and puts the four bytes
    // at +0x04 of the block it is handed -- which is +0x10C of the record, the
    // address field. It is already restored, as nfs::net::IPv4SocketAddress::ParseQuad,
    // and that restoration says the same about the two arguments and about
    // where the answer lands; the answer itself is discarded here exactly as
    // the original discards it.
    IPv4SocketAddress::ParseQuad(
        Bytes(record, 0x108), reinterpret_cast<const char*>(Bytes(record, 0x08)));

    // So this second look at the address field is not redundant: it is asking
    // whether the target was written as a number. It was, and there is nothing
    // to look up; it was not, and the four bytes are still zero and the
    // address the caller brought is used instead.
    if (NetworkAddress(record, 0x10c) == 0) {
        const unsigned address = arguments->address;
        Bytes(record, 0x10c)[3] = static_cast<unsigned char>(address);
        Bytes(record, 0x10c)[2] = static_cast<unsigned char>(address >> 8);
        Bytes(record, 0x10c)[1] = static_cast<unsigned char>(address >> 16);
        Bytes(record, 0x10c)[0] = static_cast<unsigned char>(address >> 24);
    }

    int lowPort;
    if (target[taken] == ':') {
        const char* const text = target + taken + 1;
        const int high = ::nfs::str::numbers::IntegerParser::Decimal32(text);
        Bytes(record, 0x10a)[0] = static_cast<unsigned char>(high >> 8);
        lowPort = ::nfs::str::numbers::IntegerParser::Decimal32(text);
    } else {
        lowPort = arguments->port;
        Bytes(record, 0x10a)[0] = static_cast<unsigned char>(lowPort >> 8);
    }
    Bytes(record, 0x10a)[1] = static_cast<unsigned char>(lowPort);

    if (NetworkAddress(record, 0x10c) == 0) {
        const int pending = static_cast<int>(reinterpret_cast<uintptr_t>(AddressLookupRecord::Create(
            reinterpret_cast<const char*>(Bytes(record, 0x08)), 0x7530)));
        // Native859E09 publishes the lookup before state118 at 859E0C.
        *reinterpret_cast<volatile int*>(Bytes(record, 0x04)) = pending;
        *reinterpret_cast<volatile int*>(Bytes(record, 0x118)) = 1;
        return 0;
    }

    ::nfs::StoreWord(record, 0x118, 2);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858780, nfs::net::TransportStream::ResetStore);
NFS_DIAGNOSTIC_CODE(0x00858780, nfs::net::TransportStream::ResetStore);
NFS_BIND_CODE(0x00859b60, nfs::net::TransportStream::Create);
NFS_DIAGNOSTIC_CODE(0x00859b60, nfs::net::TransportStream::Create);
NFS_BIND_CODE(0x00859b90, nfs::net::TransportStream::Clear);
NFS_DIAGNOSTIC_CODE(0x00859b90, nfs::net::TransportStream::Clear);
NFS_BIND_CODE(0x00859ba0, nfs::net::TransportStream::Destroy);
NFS_DIAGNOSTIC_CODE(0x00859ba0, nfs::net::TransportStream::Destroy);
NFS_BIND_CODE(0x00859e40, nfs::net::TransportStream::Reset);
NFS_DIAGNOSTIC_CODE(0x00859e40, nfs::net::TransportStream::Reset);
NFS_BIND_CODE(0x00859c90, nfs::net::TransportStream::Open);
NFS_DIAGNOSTIC_CODE(0x00859c90, nfs::net::TransportStream::Open);
