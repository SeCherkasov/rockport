#include "game/net/parameters/parameter_lookup.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/transport/socket_subsystem.h"
#include "game/net/transport/network_word_order.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::net {
int EvaluateRule_852910(const void* rule, const void* facts);;
using EvaluateRule_852910Fn = int(const void* rule, const void* facts);;
}  // namespace nfs::net


// Network address formatting, session accessors, and the polling gate.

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

// The socket query writes a DWORD and a WORD; the formatter reads their bytes.
struct HardwareAddressQueryBuffer {
    unsigned firstFour;
    unsigned short lastTwo;
    unsigned char reserved[10];
};
static_assert(offsetof(HardwareAddressQueryBuffer, lastTwo) == 4);
static_assert(sizeof(HardwareAddressQueryBuffer) == 16);

struct HardwareAddressCache {
    HardwareAddressQueryBuffer queryBuffer;
    char text[16];
};

constinit HardwareAddressCache hardwareAddressCache{};

// The nibble table the "$hex" formatting reads, "0123456789abcdef" at
// 0x008C68A0. The '$' and the format that follows it live in the same string.
const char* HexDigits() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C68A0));
}

// These call sites read the global cookie at the check.
void CheckCookie() {
    ::nfs::runtime::StackCookie::CheckNative(::nfs::runtime::SecurityCookieWord());
}

}  // namespace

// -------------------------------------------------------- "$hex" identifiers

// 0x0083FCF0. Six bytes fetched once into 0x009C36C0 and spelled out at
// 0x009C36D4 as a '$' and twelve lower case hex digits. The '$' doubles as the
// "already done" flag: a non-zero first byte answers the buffer as it stands.
//
// The high nibble of each byte is written after the low nibble of the next one
// -- the original interleaves the two to keep one register free -- which makes
// no difference to what ends up in the buffer.
const char* FormatSixBytes_83fcf0() {
    char* const out = hardwareAddressCache.text;
    auto* const source = reinterpret_cast<unsigned char*>(&hardwareAddressCache.queryBuffer);
    if (out[0] != '\0') {
        return out;
    }
    if (SocketSubsystem::Query(SocketQuery::HardwareAddress, source) <= 0) {
        return out;
    }

    const char* const digits = HexDigits();
    for (unsigned index = 0; index < 6u; ++index) {
        const unsigned byte = source[index];
        out[1u + 2u * index] = digits[byte >> 4];
        out[2u + 2u * index] = digits[byte & 0x0fu];
    }
    out[0] = '$';
    out[13] = '\0';
    return out;
}

// 0x0083FFA0. The same "$%08x" spelling, but of one word read through a
// pointer and byte swapped first. A null pointer and a pointer that is not a
// multiple of four are both refused with zero; the original tests only the low
// byte for the second, which is the same test.
int FormatDollarHex_83ffa0(char* destination, const unsigned* source) {

    if (source == nullptr) {
        return 0;
    }
    if ((reinterpret_cast<unsigned>(source) & 3u) != 0u) {
        return 0;
    }

    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        destination, reinterpret_cast<const char*>(NFS_AT(rdata_008C68A0, 0x10)),
        NetworkWordOrder::Reverse32(*source));
    return 1;
}

// 0x0083FFD0. The same again, of the word 0x0083CD40 answers for "addr".
//
// The alignment test survives here from whatever this was inlined out of: the
// original tests the low byte of `esp+0x0C`, its own frame, not the value. A
// stack pointer is always a multiple of four, so the branch is never taken and
// there is nothing here to write down. The answer is one on every path,
// including the one the test would have skipped.
int FormatDollarHex_83ffd0(char* destination) {

    const unsigned value =
        static_cast<unsigned>(SocketSubsystem::Query(SocketQuery::Address));
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        destination, reinterpret_cast<const char*>(NFS_AT(rdata_008C68A0, 0x10)),
        NetworkWordOrder::Reverse32(value));
    return 1;
}

// 0x0083FF70. Answer the caller's word with what 0x0085EA90 makes of the index
// one past the one asked for, byte swapped. A buffer under four bytes is
// refused with zero, and the size of what was written -- nine -- is the answer
// otherwise, which is more than the four bytes it wrote.
int Fetch_83ff70(unsigned* out, int size, unsigned index) {
    if (size < 4) {
        return 0;
    }
    *out = NetworkWordOrder::Reverse32(
        ParameterValueReader::ParseUnsigned32(
            reinterpret_cast<const char*>(index + 1u), nullptr, 0x10));
    return 9;
}

// --------------------------------------------------------- session accessors

// 0x00840470. Put the same three fields back where a fresh object has them:
// no clock, -1 for the value and a counter of zero. The object arrives in eax
// and is answered back untouched, which is what the original leaves there.
void* NFS_REGPARM3 Reset_840470(void* self) {
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0xffffffffu;
    At<unsigned>(self, 0x24) = 0u;
    return self;
}

// 0x00840C60. The tag to field table: thirteen four character tags, each one
// answering either an offset into the object or a word held in it.
//
// The tags are compared as words in the order the bytes lie in memory, so
// "acct" is 0x61636374 read the other way round; they are written here as the
// original's constants with the four characters beside them. Two of the
// thirteen are not fields at all: "vers" and "slus" go on to a search through
// the text at +0x48, and the original reaches it with a tail jump after
// rewriting both of its own argument slots.
void* FieldForTag_840c60(void* self, unsigned tag) {
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    switch (tag) {
        case 0x61636374u:  // "acct"
        case 0x75736572u:  // "user"
            return bytes + 0x158c;
        case 0x61757464u:  // "autd"
            return bytes + 0x148;
        case 0x6c697374u:  // "list"
            return At<void*>(self, 0x1834);
        case 0x636f6e66u:  // "conf"
            return bytes + 0x588;
        case 0x70617274u:  // "part"
            return bytes + 0x548;
        case 0x70657264u:  // "perd"
            return bytes + 0x348;
        case 0x70657273u:  // "pers"
            return bytes + 0x15a8;
        case 0x726f6f6du:  // "room"
            return bytes + 0x17ec;
        case 0x73656c66u:  // "self"
            return bytes + 0x15a0;
        case 0x73657276u:  // "serv"
            return bytes + 0x2098;
        case 0x76657273u:  // "vers"
            return const_cast<char*>(::nfs::net::ParameterLookup::Find(
                reinterpret_cast<const char*>(bytes + 0x48),
                reinterpret_cast<const char*>(NFS_AT(rdata_008B6DA0))));
        case 0x736c7573u:  // "slus"
            return const_cast<char*>(::nfs::net::ParameterLookup::Find(
                reinterpret_cast<const char*>(bytes + 0x48),
                reinterpret_cast<const char*>(NFS_AT(rdata_008B6D98))));
        default:
            return nullptr;
    }
}

// 0x00840D60. The writing half of the same idea, over three tags only. Two of
// them answer what stood in the field before; "dobj" answers zero, and so does
// a tag none of the three match.
unsigned SetFieldForTag_840d60(void* self, unsigned tag, unsigned value) {
    if (tag == 0x646f626au) {  // "dobj"
        At<unsigned>(self, 0x10) = value;
        return 0u;
    }
    if (tag == 0x6974696du) {  // "itim"
        const unsigned previous = At<unsigned>(self, 0x30);
        At<unsigned>(self, 0x30) = value;
        return previous;
    }
    if (tag == 0x7274696du) {  // "rtim"
        const unsigned previous = At<unsigned>(self, 0x34);
        At<unsigned>(self, 0x34) = value;
        return previous;
    }
    return 0u;
}

// 0x00840E90. Two objects into 0x00852910, at +0x1810 of the first and +0x100
// of the second -- and in the other order than they arrived, which the
// original does by writing both argument slots before its tail jump. Either
// one null answers zero without the call.
int Forward_840e90(void* first, void* second) {
    using CompareFn = int(void*, void*);

    if (first == nullptr) {
        return 0;
    }
    if (second == nullptr) {
        return 0;
    }
    return ::nfs::Named<::nfs::net::EvaluateRule_852910Fn>(&::nfs::net::EvaluateRule_852910)(
        static_cast<unsigned char*>(second) + 0x100,
        static_cast<unsigned char*>(first) + 0x1810);
}

// 0x00840F70. Four records of 0xD4 bytes from +0x1D70 compared by name, and
// the answer is the same record counted from +0x1D48 instead -- 0x28 bytes in
// front of the name, which is where the record actually begins. No match
// answers zero.
void* FindNamed_840f70(void* self, const char* name) {
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    for (unsigned index = 0; index < 4u; ++index) {
        if (::nfs::net::ProtocolAscii::CompareNameClasses(
                name, reinterpret_cast<const char*>(bytes + 0x1d70 + 0xd4u * index)) == 0) {
            return bytes + 0x1d48 + 0xd4u * index;
        }
    }
    return nullptr;
}

// ------------------------------------------------------------- once not taken
//
// The rest of this batch was once left to the original: some entered with
// arguments in edi or esi, which no convention of core/original.h names,
// the others reached through OriginalAt elsewhere in the tree. All are
// replaced since, each in its own file under net/, the register arguments
// through the core/preserve.h thunks and the OriginalAt sites turned CodeAt:
//
//   0x00840010  net/timerrecord.cpp     0x00841510  net/linkdeadlines.cpp
//   0x0083FAF0  net/transport/ipv4_socket_address.cpp
//   0x00840590  net/slottables.cpp
//   0x008412C0  net/sessionreset.cpp
//   0x00841010  net/oncehandler.cpp     0x008414B0  net/handlertable.cpp
//   0x00841220  net/sessionopen.cpp

}  // namespace nfs::net

NFS_BIND_CODE(0x0083fcf0, nfs::net::FormatSixBytes_83fcf0);
NFS_DIAGNOSTIC_CODE(0x0083fcf0, nfs::net::FormatSixBytes_83fcf0);
NFS_BIND_CODE(0x0083ff70, nfs::net::Fetch_83ff70);
NFS_DIAGNOSTIC_CODE(0x0083ff70, nfs::net::Fetch_83ff70);
NFS_BIND_CODE(0x0083ffa0, nfs::net::FormatDollarHex_83ffa0);
NFS_DIAGNOSTIC_CODE(0x0083ffa0, nfs::net::FormatDollarHex_83ffa0);
NFS_BIND_CODE(0x0083ffd0, nfs::net::FormatDollarHex_83ffd0);
NFS_DIAGNOSTIC_CODE(0x0083ffd0, nfs::net::FormatDollarHex_83ffd0);
NFS_BIND_CODE(0x00840470, nfs::net::Reset_840470);
NFS_DIAGNOSTIC_CODE(0x00840470, nfs::net::Reset_840470);
NFS_BIND_CODE(0x00840c60, nfs::net::FieldForTag_840c60);
NFS_DIAGNOSTIC_CODE(0x00840c60, nfs::net::FieldForTag_840c60);
NFS_BIND_CODE(0x00840d60, nfs::net::SetFieldForTag_840d60);
NFS_DIAGNOSTIC_CODE(0x00840d60, nfs::net::SetFieldForTag_840d60);
NFS_BIND_CODE(0x00840e90, nfs::net::Forward_840e90);
NFS_DIAGNOSTIC_CODE(0x00840e90, nfs::net::Forward_840e90);
NFS_BIND_CODE(0x00840f70, nfs::net::FindNamed_840f70);
NFS_DIAGNOSTIC_CODE(0x00840f70, nfs::net::FindNamed_840f70);
