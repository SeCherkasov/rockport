#include "game/net/transport/protocol_ascii.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include <bit>

namespace nfs::net {
namespace {
signed char Fold(signed char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<signed char>(c ^ 0x20) : c;
}
} // namespace

int ProtocolAscii::HashSignedBytes(const char* text) {
    const auto* cursor = reinterpret_cast<const volatile signed char*>(text);
    signed char current = *cursor;
    unsigned hash = 0u;
    while (current != 0) {
        const unsigned spread = (hash << 5) ^
            static_cast<unsigned>(std::bit_cast<int>(hash) >> 27);
        const unsigned character = static_cast<unsigned>(static_cast<int>(current));
        current = cursor[1];
        hash = spread ^ character;
        ++cursor;
    }
    return std::bit_cast<int>(hash);
}

int ProtocolAscii::MatchesIncoming(const volatile unsigned* cells) {
    const auto* const needle = reinterpret_cast<const volatile signed char*>(cells[1]);
    if (needle == nullptr || needle[0] == 0) return 1;
    const auto* const text = reinterpret_cast<const volatile signed char*>(cells[0]);
    if (text == nullptr || text[0] == 0) return 0;
    const auto* const classes = reinterpret_cast<const volatile unsigned char*>(
        NFS_AT(rdata_008C6F30));
    unsigned start = 0u;
    for (;;) {
        unsigned left = start;
        unsigned right = 0u;
        for (;;) {
            unsigned char textClass;
            do {
                textClass = classes[static_cast<int>(text[left])];
                ++left;
            } while (textClass == 1u);
            unsigned char needleClass;
            do {
                needleClass = classes[static_cast<int>(needle[right])];
                ++right;
            } while (needleClass == 1u);
            if (needleClass == 0u) return 1;
            if (textClass == 0u || textClass != needleClass) break;
        }
        const signed char next = text[start + 1u];
        ++start;
        if (next == 0) return 0;
    }
}

int ProtocolAscii::MatchesClassSequence(const char*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&MatchesIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int ProtocolAscii::CompareNoCase(const char* left, const char* right) {
    const auto* a = reinterpret_cast<const volatile signed char*>(left);
    const auto* b = reinterpret_cast<const volatile signed char*>(right);
    for (;;) {
        const signed char mine = Fold(*a++);
        const signed char theirs = Fold(*b++);
        const int difference = static_cast<int>(mine) - static_cast<int>(theirs);
        if (mine == 0 || difference != 0) return difference;
    }
}

int ProtocolAscii::CompareNoCaseStack(const char* left, const char* right) {
    return CompareNoCase(left, right);
}

// 0x0084C110. Compare two strings through the class table at 0x008C6F30,
// skipping every character the table maps to 1. The index into the table is
// a SIGNED byte, so a character above 0x7F reads the 128 bytes BELOW the
// table -- that is the original's own addressing and it is kept.
int ProtocolAscii::CompareNameClasses(const char* left, const char* right) {
    const unsigned char* const table =
        reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008C6F30));
    for (;;) {
        unsigned char a;
        do {
            a = table[static_cast<signed char>(*left++)];
        } while (a == 1u);
        unsigned char b;
        do {
            b = table[static_cast<signed char>(*right++)];
        } while (b == 1u);
        const int diff = static_cast<int>(a) - static_cast<int>(b);
        if (diff != 0) {
            return diff;
        }
        if (a == 0u) {
            return 0;
        }
    }
}

const char* ProtocolAscii::FindNoCase(const char* text, const char* sought) {
    const auto* cursor = reinterpret_cast<const volatile signed char*>(text);
    if (*cursor == 0) return nullptr;
    for (;;) {
        const auto* const start = cursor;
        const auto* key = reinterpret_cast<const volatile signed char*>(sought);
        signed char mine;
        signed char theirs;
        for (;;) {
            mine = Fold(*cursor++);
            theirs = Fold(*key++);
            if (mine != theirs || mine == 0) break;
            if (theirs == 0) break;
        }
        if (theirs == 0) {
            return reinterpret_cast<const char*>(const_cast<const signed char*>(start));
        }
        if (*cursor == 0) return nullptr;
    }
}

const char* ProtocolAscii::FindAfterNewlines(const char* text, const char* sought) {
    const char* cursor = ::nfs::str::bytes::FindSubstring(text, sought);
    if (cursor != nullptr) {
        while (*cursor == '\n') ++cursor;
    }
    return cursor;
}

const char* ProtocolAscii::FindNoCaseEntry() {
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&FindNoCase) : "eax", "ecx", "edx", "memory", "cc");
}

const char* ProtocolAscii::FindAfterNewlinesEntry() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&FindAfterNewlines) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x00846110, nfs::net::ProtocolAscii::CompareNoCaseStack);
NFS_DIAGNOSTIC_CODE(0x00846110, nfs::net::ProtocolAscii::CompareNoCaseStack);
NFS_BIND_CODE(0x0084c110, nfs::net::ProtocolAscii::CompareNameClasses);
NFS_DIAGNOSTIC_CODE(0x0084c110, nfs::net::ProtocolAscii::CompareNameClasses);
NFS_BIND_CODE(0x0084a790, nfs::net::ProtocolAscii::HashSignedBytes);
NFS_DIAGNOSTIC_CODE(0x0084a790, nfs::net::ProtocolAscii::HashSignedBytes);
NFS_BIND_CODE(0x0084c160, nfs::net::ProtocolAscii::MatchesClassSequence);
NFS_DIAGNOSTIC_CODE(0x0084c160, nfs::net::ProtocolAscii::MatchesClassSequence);
NFS_BIND_CODE(0x0084c580, nfs::net::ProtocolAscii::CompareNoCase);
NFS_DIAGNOSTIC_CODE(0x0084c580, nfs::net::ProtocolAscii::CompareNoCase);
NFS_BIND_CODE(0x008548e0, nfs::net::ProtocolAscii::CompareNoCase);
NFS_DIAGNOSTIC_CODE(0x008548e0, nfs::net::ProtocolAscii::CompareNoCase);
NFS_BIND_CODE(0x008630d0, nfs::net::ProtocolAscii::CompareNoCase);
NFS_DIAGNOSTIC_CODE(0x008630d0, nfs::net::ProtocolAscii::CompareNoCase);
NFS_BIND_CODE(0x00854920, nfs::net::ProtocolAscii::FindNoCaseEntry);
NFS_DIAGNOSTIC_CODE(0x00854920, nfs::net::ProtocolAscii::FindNoCaseEntry);
NFS_BIND_CODE(0x00863ca0, nfs::net::ProtocolAscii::FindAfterNewlinesEntry);
NFS_DIAGNOSTIC_CODE(0x00863ca0, nfs::net::ProtocolAscii::FindAfterNewlinesEntry);
