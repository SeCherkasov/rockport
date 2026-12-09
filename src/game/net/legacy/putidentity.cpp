#include "game/net/transport/protocol_ascii.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/net/transport/broadcast_registry.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/legacy/documentparserprefix.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

}  // namespace nfs::net



namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image, read and never written, at exactly the
// address the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// ----------------------------------------------------------------- online

// 0x00842940. The identity part of a lobby request: nine named fields written
// into the query buffer at +0x10C of the session, which the first store
// empties. Every name is a four-letter tag of the image and every value is a
// fixed offset into the account record.
//
// The buffer is 0x100 bytes and each field is told so; the writer at
// 0x0083C880 is what enforces it.
int PutIdentity_842940(void* session, const void* account) {
    char* const query = &At<char>(session, 0x10c);
    query[0] = '\0';

    const unsigned char* const record =
        static_cast<const unsigned char*>(account);


    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6D40)),
        reinterpret_cast<const char*>(record));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008C6AC0)),
        reinterpret_cast<const char*>(record + 0x14));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6DC0)),
        reinterpret_cast<const char*>(record + 0x34));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008C6AB8)),
        reinterpret_cast<const char*>(record + 0x54));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6DD8)),
        reinterpret_cast<const char*>(record + 0x74));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6DE0)),
        reinterpret_cast<const char*>(record + 0x78));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6D98)),
        reinterpret_cast<const char*>(record + 0x7c));
    ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_0089EBF8)),
        reinterpret_cast<const char*>(record + 0x9c));
    return ::nfs::net::PutEscapedParameter(query, 0x100, Text(NFS_AT(rdata_008B6D8C, 0x8)),
               reinterpret_cast<const char*>(record + 0xc4));
}

// 0x00836590. Which record of the sixteen-entry table at [+0x04] the object is
// standing on, and the housekeeping that goes with asking.
//
// The question is only answered for the key the object is currently keyed to:
// the index at +0x58 picks one of the words from +0x18, and a key that is not
// that one answers nothing at all.
//
// The record is picked by looking the four-letter code at +0x18C up in the
// table of codes at 0x0090D2D0. The walk is written twice -- the first code is
// tested before the loop, so the running count is the index of the match --
// and a code that is in the table nowhere leaves the count at sixteen, which
// the store below folds back to zero.
//
// Whatever was held at +0x60 is given back before the answer is built, and
// +0x5C is emptied whether anything was held or not.
//
// The last code of the table, 'down' (the spelling is reversed in the image),
// is the one that is not answered in place: its record is copied into the
// object at +0x08, the tail pointer at +0x10 is aimed at +0x190, and the first
// word of the copy is struck out with -1. The other fifteen answer with the
// address of the record itself.
void* ResolveBinding_836590(void* self, int key) {
    if (key != At<int>(self, 0x18 + 4u * At<unsigned>(self, 0x58))) {
        return nullptr;
    }

    unsigned index = 0;
    // Opaque, or GCC unrolls the walk and folds every step of it into its own
    // literal -- fourteen addresses the original never names, because it walks
    // the table by register from 0x0090D2D4.
    const unsigned* codes = reinterpret_cast<const unsigned*>(NFS_AT(data_0090D2D0, 0x4));
    asm("" : "+r"(codes));
    if (At<unsigned>(self, 0x18c) != Global<unsigned>(NFS_AT(data_0090D2D0))) {
        while (index < 0x10) {
            const unsigned code = At<unsigned>(self, 0x18c);
            const unsigned candidate = codes[index];
            ++index;
            if (code == candidate) {
                break;
            }
        }
    }

    const int held = At<int>(self, 0x60);
    At<int>(self, 0x5c) = 0;
    if (held != -1) {
        DocumentParserRuntimePrefix::AdjustStack(
            static_cast<DocumentParserRuntimePrefix*>(self), held, 1);
        At<int>(self, 0x60) = -1;
    }

    if (index >= 0x10) {
        index = 0;
    }

    unsigned char* const table = At<unsigned char*>(self, 0x4);
    unsigned char* const record = table + 16u * index;
    if (At<unsigned>(self, 0x18c) != 0x646f776eu) {
        return record;
    }

    unsigned char* const held_copy = &At<unsigned char>(self, 0x8);
    At<unsigned>(held_copy, 0x0) = At<unsigned>(record, 0x0);
    At<unsigned>(held_copy, 0x4) = At<unsigned>(record, 0x4);
    At<unsigned>(held_copy, 0x8) = At<unsigned>(record, 0x8);
    At<unsigned>(held_copy, 0xc) = At<unsigned>(record, 0xc);
    At<void*>(self, 0x10) = &At<unsigned char>(self, 0x190);
    At<unsigned>(held_copy, 0x0) = 0xffffffffu;
    return held_copy;
}
namespace {

// ----------------------------------------------------------------- packets

// The `rep movsd` / `rep movsb` pair the original ends with. Written as the
// string operation rather than as a loop: at -O3 a loop over bytes turns into
// a call to memcpy, and there is no C runtime beside the game.
void MoveBytes(void* destination, const void* source, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(tail)
                     :
                     : "memory");
}

// The four bytes at an offset, most significant first. The original spells it
// out every time -- `mov ch,[r]; mov cl,[r+1]; shl ecx,8; or ecx,...` -- and
// it is the wire order, not the machine's.
unsigned BigEndian32(const void* base, unsigned offset) {
    const unsigned char* const p =
        static_cast<const unsigned char*>(base) + offset;
    return (static_cast<unsigned>(p[0]) << 24) |
           (static_cast<unsigned>(p[1]) << 16) |
           (static_cast<unsigned>(p[2]) << 8) | static_cast<unsigned>(p[3]);
}

unsigned BigEndian16(const void* base, unsigned offset) {
    const unsigned char* const p =
        static_cast<const unsigned char*>(base) + offset;
    return (static_cast<unsigned>(p[0]) << 8) | static_cast<unsigned>(p[1]);
}

}  // namespace

// 0x00855E40. A received datagram turned into a queued record.
//
// It takes all three of its arguments in registers and none on the stack --
// the length in eax, the datagram in edx, the header in ecx -- which is the
// regparm-three shape MSVC 7.1 handed out on its own. Its one caller at
// 0x00855FE3 loads exactly those three and pushes nothing.
//
// The length is the whole datagram; 0x24 of it is the header, so the payload
// is what is left, and a datagram shorter than the header or longer than
// 0x400 of payload is refused. So is one whose word at +0x1C is not the tag
// 0x67535073.
//
// The record is 0x18 bytes plus the payload: the sequence at +8 and the time
// at +0xC are read from the wire most significant byte first, +0x10 is the
// payload length, +0x14 marks the record as this kind and the payload itself
// begins at +0x16 -- unaligned, which is why the copy is the original's
// string operation and not a struct assignment.
//
// The time at +0xC is measured against the datagram's own base at +0x20, and a
// difference of exactly nought is pushed to one: nought is what the reader
// below takes for "not set".
void* NFS_REGPARM3 MakeQueuedPacket_855e40(int length, const void* datagram,
                                           const void* header) {
    const int payload = length - 0x24;
    if (payload < 0 || payload > 0x400) {
        return nullptr;
    }
    if (At<unsigned>(datagram, 0x1c) != 0x67535073u) {
        return nullptr;
    }

    void* const record =
        ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(payload) + 0x18u);
    if (record == nullptr) {
        return nullptr;
    }

    At<unsigned>(record, 0x0) = 0;
    At<unsigned>(record, 0x8) = BigEndian32(datagram, 0xc);
    At<unsigned>(record, 0xc) =
        BigEndian32(header, 0x8) - At<unsigned>(datagram, 0x20);
    At<unsigned>(record, 0x10) = static_cast<unsigned>(payload);
    At<unsigned>(record, 0x4) = BigEndian16(datagram, 0x1a);
    At<unsigned char>(record, 0x15) = At<unsigned char>(datagram, 0x18);
    At<unsigned char>(record, 0x14) = 0;

    MoveBytes(static_cast<unsigned char*>(record) + 0x16,
              static_cast<const unsigned char*>(datagram) + 0x24,
              static_cast<unsigned>(payload));

    if (At<unsigned>(record, 0xc) == 0) {
        At<unsigned>(record, 0xc) = 1;
    }
    return record;
}
namespace {

// ------------------------------------------------------------------ strings

// `rep stosl`, for the same reason MoveBytes is written as `rep movsl`.
void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory");
}

}  // namespace

// 0x0084d0f0. A linear scan over an array of fixed-stride records looking for
// one that names both a resource and a kind, and answering with the handle the
// record carries.
//
// `owner` is checked for null before anything else, and the whole walk is
// skipped when it is; the answer in that case is `fallback`, the fifth
// argument, which is also what comes back when the walk finds nothing. MSVC
// returns it by writing into the fifth argument's own stack slot and reading
// it back out (0x0084d19b), which is the same value seen twice, not two
// answers.
//
// The array runs from `owner[0x28]` to `owner[0x2c]`, exclusive, with a stride
// of 0x1a4. A record is passed over when
//   - the byte at +0x28 is zero (its kind string is empty),
//   - the word at +0x19c is not zero (it is busy),
//   - a name was asked for and the name at +8 is not it,
//   - a kind was asked for and the kind at +0x28 is not it,
//   - the handle at +0x194 is zero.
// A name or kind of null, and one that points at an empty string, both mean
// "do not ask": the original tests the pointer and then its first byte
// (0x0084d139 and 0x0084d13b).
//
// The comparison is 0x0084c580, a case-insensitive strcmp folding only
// 'A'..'Z' down, and it takes its two arguments in eax and edx -- one of the
// register handouts MSVC 7.1 made outside any convention. It is reached with
// exactly two declared parameters so that ecx is left alone. Note that the two
// call sites hand it their arguments in opposite orders: the name is compared
// as Compare(wanted, record+8) and the kind as Compare(record+0x28, wanted).
// The comparison is not symmetric in its answer's sign, but both sites only
// ask whether the answer is zero, so the order does not change the outcome --
// it is preserved because it is what the original does.
//
// On a hit the record's second word at +0x198 is handed to `out` when `out` is
// not null, and the handle at +0x194 is the answer.
std::uint32_t BroadcastRegistry::FindValue(
    const BroadcastRegistry* owner, const char* name, const char* kind,
    std::uint32_t* out, std::uint32_t fallback) {
    if (owner == nullptr) {
        return fallback;
    }


    const unsigned char* record = At<const unsigned char*>(owner, 0x28);
    const unsigned char* const end = At<const unsigned char*>(owner, 0x2c);
    if (record == end) {
        return fallback;
    }

    do {
        const char* const record_kind =
            reinterpret_cast<const char*>(record + 0x28);
        const char* const record_name =
            reinterpret_cast<const char*>(record + 8);

        if (*record_kind != '\0' && At<unsigned>(record, 0x19c) == 0) {
            bool matched = true;
            if (name != nullptr && *name != '\0') {
                if (::nfs::net::ProtocolAscii::CompareNoCase(name, record_name) != 0) {
                    matched = false;
                }
            }
            if (matched && kind != nullptr && *kind != '\0') {
                if (::nfs::net::ProtocolAscii::CompareNoCase(record_kind, kind) != 0) {
                    matched = false;
                }
            }
            if (matched) {
                const auto value = At<std::uint32_t>(record, 0x194);
                if (value != 0) {
                    if (out != nullptr) {
                        *out = At<std::uint32_t>(record, 0x198);
                    }
                    return value;
                }
            }
        }

        record += 0x1a4;
    } while (record != end);

    return fallback;
}

// 0x0083cbf0. Fills `status` with the NetBIOS adapter status of the first
// adapter that answers, and returns 0 for that, -1 for none.
//
// 0x00862110 is six bytes of `jmp DWORD PTR ds:0x8902dc`, and the slot is
// NETAPI32!Netbios -- one stdcall argument, the answer a UCHAR return code in
// al with nought for success. The 0x40-byte block it is handed is an NCB, and
// every offset the original writes is one of its fields: command at +0, the
// buffer pointer at +4, its length at +8, the call name at +0xa, the local
// name at +0x1a, and the adapter number at +0x30.
//
// Two commands are issued. 0x32 is NCBRESET, sent to adapter 0, then 1, and so
// on to 9; the block is filled once before the first and only the adapter
// number moves between tries, which is what lets the loop stand where it does
// in the original. The first adapter that answers nought is the one used, and
// running past nine is the -1.
//
// 0x33 is NCBASTAT, and its block is built from scratch: the caller's buffer
// with 0xf0 for its length, the seventeen bytes at 0x008c67b8 for the name the
// status is asked about, and the adapter the reset found. Its answer is the
// answer of the whole function, nought or not.
//
// The two fills are `rep stos` in the original and stay one instruction here:
// written as a loop at -O3 they would turn into a call to a memset that is not
// beside the game.
int QueryAdapterStatus_83cbf0(void* status) {
    typedef unsigned char NFS_STDCALL NetbiosFn(void*);

    unsigned char block[0x40] __attribute__((aligned(4)));

    FillDwords(block, 0, 0x10);
    block[0x00] = 0x32;
    block[0x30] = 0x00;

    unsigned char adapter = 0;
    for (;;) {
        if (::nfs::CodeAt<NetbiosFn>(0x00862110u)(block) == 0) {
            break;
        }
        adapter = static_cast<unsigned char>(block[0x30] + 1);
        block[0x30] = adapter;
        if (adapter >= 0x0a) {
            return -1;
        }
    }

    adapter = block[0x30];
    if (adapter >= 0x0a) {
        return -1;
    }

    FillDwords(block, 0, 0x10);
    block[0x00] = 0x33;
    ::nfs::StoreWord(block, 0x04, reinterpret_cast<unsigned>(status));
    block[0x08] = 0xf0;  // the word at +8 is the buffer length, 0x00f0
    block[0x09] = 0x00;
    ::nfs::StoreWord(block, 0x0a, Global<unsigned>(NFS_AT(rdata_008C67A8, 0x10)));
    ::nfs::StoreWord(block, 0x0e, Global<unsigned>(NFS_AT(rdata_008C67A8, 0x14)));
    ::nfs::StoreWord(block, 0x12, Global<unsigned>(NFS_AT(rdata_008C67A8, 0x18)));
    ::nfs::StoreWord(block, 0x16, Global<unsigned>(NFS_AT(rdata_008C67A8, 0x1c)));
    block[0x1a] = Global<unsigned char>(NFS_AT(rdata_008C67A8, 0x20));
    block[0x30] = adapter;

    return ::nfs::CodeAt<NetbiosFn>(0x00862110u)(block) != 0 ? -1 : 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842940, nfs::net::PutIdentity_842940);
NFS_DIAGNOSTIC_CODE(0x00842940, nfs::net::PutIdentity_842940);
NFS_BIND_CODE(0x00836590, nfs::net::ResolveBinding_836590);
NFS_DIAGNOSTIC_CODE(0x00836590, nfs::net::ResolveBinding_836590);
NFS_BIND_CODE(0x00855e40, nfs::net::MakeQueuedPacket_855e40);
NFS_DIAGNOSTIC_CODE(0x00855e40, nfs::net::MakeQueuedPacket_855e40);
NFS_BIND_CODE(0x0084d0f0, nfs::net::BroadcastRegistry::FindValue);
NFS_DIAGNOSTIC_CODE(0x0084d0f0, nfs::net::BroadcastRegistry::FindValue);
NFS_BIND_CODE(0x0083cbf0, nfs::net::QueryAdapterStatus_83cbf0);
NFS_DIAGNOSTIC_CODE(0x0083cbf0, nfs::net::QueryAdapterStatus_83cbf0);
