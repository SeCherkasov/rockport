#include "game/net/documents/web_offer_control_text.h"
#include "game/net/legacy/cweboffer.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/string/byte_string.h"
#include "game/string/numbers/integer_parser.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep49 {
char* CaseFind_846040(const char*, const char*);
}

namespace nfs::net {
namespace {

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
unsigned Address(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
char* Advance(char* pointer, unsigned bytes) {
    return reinterpret_cast<char*>(Address(pointer) + bytes);
}
char* DelimiterOrEnd(char* from, const char* delimiter) {
    char* const found = const_cast<char*>(str::bytes::FindSubstring(from, delimiter));
    return found != nullptr ? found : Advance(from, ::nfs::TextLength(from));
}
int Compare(const char* left, const char* right) {
    return ::nfs::net::ProtocolAscii::CompareNoCase(left, right);
}
volatile CWebOffer& State(CWebOffer* offer) {
    return *offer;
}
char* Cursor(const CWebOffer* offer) {
    return const_cast<char*>(static_cast<const volatile CWebOffer*>(offer)->field_1210);
}
unsigned CopyOutput(CWebOffer* offer, const char* text) {
    return static_cast<unsigned>(nfs::str::bytes::CopyTerminated(&offer->field_8, 0x100, text));
}
void ExpandField(CWebOffer* offer, const char* key, char* line, const char* fallback) {
    const char* const value = ParameterLookup::Find(offer->commandFields, key);
    (void)ParameterValueReader::Read(value, line, 0x400, fallback);
}

}  // namespace

char* CWebOffer::FindMarker(CWebOffer* offer, char* from, const char* key) {
    char* found = nullptr;
    char* cursor = from;
    bool passedSection = false;
    while (cursor != nullptr) {
        cursor = DelimiterOrEnd(cursor, Text(NFS_AT(rdata_008C6A64, 8)));
        if (passedSection && Compare(key, Text(NFS_AT(rdata_008C6A64))) == 0) {
            found = cursor;
            break;
        }
        if (*cursor == '\0') { break; }
        if (Compare(key, Text(NFS_AT(rdata_008C6A5C))) == 0 ||
            (Compare(key, Text(NFS_AT(rdata_008C6A54))) == 0 && cursor[2] == '*')) {
            found = cursor;
            break;
        }
        if (sweep49::CaseFind_846040(cursor, key) == Advance(cursor, 2) &&
            static_cast<signed char>(*Advance(cursor, 2u + ::nfs::TextLength(key))) <= ' ') {
            found = cursor;
            break;
        }
        cursor = DelimiterOrEnd(cursor, Text(NFS_AT(rdata_008C6A48, 8)));
        if (Compare(key, Text(NFS_AT(rdata_008C6A48))) == 0) {
            found = cursor;
            break;
        }
        char* const before = cursor;
        char* const next = str::bytes::Find(Advance(cursor, 1), '%');
        cursor = next != nullptr ? next : Advance(before, ::nfs::TextLength(before));
        if (cursor[1] == '$') {
            if (cursor[10] != ':') { break; }
            const char* end;
            const unsigned bytes = str::numbers::IntegerParser::Parse(
                Advance(cursor, 2), &end, 16, 0);
            char* const after = Advance(cursor, bytes + 12u);
            // Read the extent before the base, after parsing the resource size.
            const unsigned capacity = static_cast<volatile CWebOffer*>(offer)->documentCapacity;
            const unsigned base = Address(static_cast<volatile CWebOffer*>(offer)->field_0);
            if (Address(after) >= base + capacity) { break; }
            if (Compare(key, Text(NFS_AT(rdata_008C6A40))) == 0) {
                found = cursor;
                break;
            }
            cursor = after;
        }
        passedSection = true;
        if (Compare(key, Text(NFS_AT(rdata_008C6A40))) == 0) { break; }
    }
    return Compare(key, ::nfs::net::WebOfferLast()) == 0 ? cursor : found;
}

unsigned CWebOffer::Navigate(CWebOffer* offer, const char* destination) {
    unsigned reply = static_cast<unsigned>(Compare(destination, Text(NFS_AT(rdata_008C6A90))));
    if (reply == 0) {
        State(offer).field_1210 = State(offer).heldDocument;
        return Address(offer);
    }
    reply = static_cast<unsigned>(Compare(destination, Text(NFS_AT(rdata_008C6A88))));
    if (reply == 0) {
        char* const held = State(offer).heldDocument;
        if (held != nullptr) {
            char* const last = FindMarker(offer, held, ::nfs::net::WebOfferLast());
            char* const document = State(offer).field_0;
            const unsigned bytes = Address(last) - Address(held);
            State(offer).field_122c = __builtin_bit_cast(int, bytes);
            memory::Copy(document, held, bytes + 1u);
        }
        char* const document = State(offer).field_0;
        State(offer).heldDocument = nullptr;
        char* const start = FindMarker(offer, document, Text(NFS_AT(rdata_008C6A80)));
        State(offer).field_1210 = start;
        if (start == nullptr) { State(offer).field_1210 = State(offer).field_0; }
        return Address(start);
    }
    reply = static_cast<unsigned>(Compare(destination, Text(NFS_AT(rdata_008C6A78))));
    if (reply == 0) {
        State(offer).field_1210 = nullptr;
        return reply;
    }
    reply = static_cast<unsigned>(nfs::str::bytes::ComparePrefix(
        destination, Text(NFS_AT(rdata_008C6A70)), 6));
    if (reply == 0) {
        State(offer).field_1210 = nullptr;
        return CopyOutput(offer, destination + 6);
    }
    reply = static_cast<unsigned>(Compare(destination, Text(NFS_AT(rdata_008C6A64))));
    if (reply == 0 || *destination == '\0') { return reply; }
    char* const start = FindMarker(offer, State(offer).field_0, destination);
    State(offer).field_1210 = start;
    return Address(start);
}

unsigned CWebOffer::RemoveSection(CWebOffer* offer, const char* name) {
    if (Compare(name, Text(NFS_AT(rdata_008C6A98))) == 0) {
        char* const held = State(offer).heldDocument;
        if (held == nullptr) { return 0; }
        const unsigned bytes = static_cast<unsigned>(State(offer).field_122c);
        memory::Copy(State(offer).field_0, held, bytes + 1u);
        char* const document = State(offer).field_0;
        State(offer).heldDocument = nullptr;
        State(offer).field_1210 = document;
        return Address(document);
    }
    char* const head = FindMarker(offer, State(offer).field_0, name);
    char* const next = FindMarker(offer, head, Text(NFS_AT(rdata_008C6A64)));
    char* const last = FindMarker(offer, next, ::nfs::net::WebOfferLast());
    if (head == nullptr || next == nullptr || last == nullptr) { return Address(last); }
    memory::Copy(head, next, Address(last) - Address(next) + 1u);
    char* const cursor = Cursor(offer);
    State(offer).heldDocument = nullptr;
    if (Address(cursor) <= Address(head)) { return Address(cursor); }
    if (Address(cursor) < Address(next)) {
        State(offer).field_1210 = head;
        return Address(cursor);
    }
    char* const adjusted = Advance(head, Address(cursor) - Address(next));
    State(offer).field_1210 = adjusted;
    return Address(adjusted);
}

unsigned CWebOffer::ApplyWithReply(CWebOffer* offer, char* line, unsigned reply) {
    char* scan = line;
    if (*scan == '\0') { return reply; }
    char* token = line;
    for (;;) {
        if (*scan == ';') {
            *scan = '\0';
            while (static_cast<signed char>(*token) <= ' ') { ++token; }
            char* argument = token;
            while (argument != scan && static_cast<signed char>(*argument) > ' ') {
                ++argument;
            }
            const bool atEnd = argument == scan;
            *argument = '\0';
            if (!atEnd) {
                while (static_cast<signed char>(*argument) <= ' ' && argument != scan) {
                    ++argument;
                }
            }
            reply = static_cast<unsigned>(Compare(token, Text(NFS_AT(rdata_008C6AB0))));
            if (reply == 0) {
                reply = Navigate(offer, argument);
            } else {
                reply = static_cast<unsigned>(Compare(token, Text(NFS_AT(rdata_008C6AA8))));
                if (reply == 0) {
                    reply = RemoveSection(offer, argument);
                } else {
                    reply = static_cast<unsigned>(Compare(token, Text(NFS_AT(rdata_008C6AA0))));
                    if (reply == 0) {
                        reply = CopyOutput(offer, argument);
                        State(offer).field_1210 = nullptr;
                    }
                }
            }
            token = scan + 1;
        }
        const unsigned char next = static_cast<unsigned char>(scan[1]);
        reply = (reply & 0xffffff00u) | next;
        ++scan;
        if (next == 0) { return reply; }
    }
}

unsigned CWebOffer::ApplyCommands(CWebOffer*, char*) {
    __asm__ volatile(
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : "i"(&CWebOffer::ApplyWithReply));
}

unsigned CWebOffer::ExpandBorrowed(const volatile unsigned* arguments) {
    const char* third = reinterpret_cast<const char*>(arguments[3]);
    CWebOffer* offer = reinterpret_cast<CWebOffer*>(arguments[0]);
    char line[0x400];
    ExpandField(offer, third, line, Text(NFS_AT(sharedZeroSentinel)));
    const char* second = reinterpret_cast<const char*>(arguments[2]);
    ExpandField(offer, second, line, line);
    const char* first = reinterpret_cast<const char*>(arguments[1]);
    ExpandField(offer, first, line, line);
    return str::bytes::Find(line, ';') != nullptr ? ApplyCommands(offer, line) :
                                                 Navigate(offer, line);
}

unsigned CWebOffer::ExpandRequestLine(CWebOffer*, const char*, const char*, const char*) {
    __asm__ volatile(
        "lea 4(%%esp), %%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&CWebOffer::ExpandBorrowed));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008421c0, nfs::net::CWebOffer::FindMarker);
NFS_DIAGNOSTIC_CODE(0x008421c0, nfs::net::CWebOffer::FindMarker);
NFS_BIND_CODE(0x00842380, nfs::net::CWebOffer::Navigate);
NFS_DIAGNOSTIC_CODE(0x00842380, nfs::net::CWebOffer::Navigate);
NFS_BIND_CODE(0x008424b0, nfs::net::CWebOffer::RemoveSection);
NFS_DIAGNOSTIC_CODE(0x008424b0, nfs::net::CWebOffer::RemoveSection);
NFS_BIND_CODE(0x008425b0, nfs::net::CWebOffer::ApplyCommands);
NFS_DIAGNOSTIC_CODE(0x008425b0, nfs::net::CWebOffer::ApplyCommands);
NFS_BIND_CODE(0x00842690, nfs::net::CWebOffer::ExpandRequestLine);
NFS_DIAGNOSTIC_CODE(0x00842690, nfs::net::CWebOffer::ExpandRequestLine);
