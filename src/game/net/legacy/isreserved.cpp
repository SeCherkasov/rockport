#include "game/string/string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
int CompareNoCase(const char* left, const char* right);
int CompareNoCaseN(const char* first, const char* second, int limit);
}  // namespace nfs::str



// IsReserved, EA library unit 00.

namespace nfs::net {
namespace {
// 0x00460DD0 bStrICmp and 0x00460D20 bStrCmp: cdecl, two words.
using Compare78bb00Fn = int(const char* left, const char* right);
// 0x00460E30 bStrNICmp: cdecl, three words.
using CompareN78bb00Fn = int(const char* left, const char* right,
                             int count);
// 0x00460C50 bStrLen: cdecl, one word.
// 0x00460F20 bStrChr: cdecl, two words.
using Find78bb00Fn = const char*(const char* text, int character);

using ExactNameList = const char* const[8];
using NamePrefixList = const char* const[2];

constexpr ExactNameList kExactNames = {
    "has entered the room",
    "has created the room",
    "has left the room",
    "has disconnected from server",
    "is now the room host",
    "is now the assistant room host",
    "Disconnected due to inactivity",
    "Maximum connection time exceeded",
};
constexpr NamePrefixList kNamePrefixes = {
    "You have been kicked out of the room by ",
    "has been kicked out of the room by ",
};

const ExactNameList& ExactNames() {
    return kExactNames;
}

const NamePrefixList& NamePrefixes() {
    return kNamePrefixes;
}

}  // namespace

// 0x0078BB00, 154 bytes. Whether a name is one of the reserved ones: an
// exact case-blind match (bStrICmp) against the eight words at 0x00905D9C,
// or one of the two prefixes at 0x00905DBC (bStrNICmp over bStrLen) with no
// space after it (bStrChr); failing both, whether the first argument, when
// given, equals the text at 0x008B68B4 (bStrCmp). Stdcall, `ret 0x8`, a
// byte answer.
unsigned char NFS_THISCALL IsReserved_78bb00(void* /*self*/, const char* kind,
                                            const char* name) {
    for (const char* exact : ExactNames()) {
        if (::nfs::Named<Compare78bb00Fn>(&::nfs::str::CompareNoCase)(name, exact) == 0) {
            return 1u;
        }
    }
    for (const char* prefix : NamePrefixes()) {
        const int length = static_cast<int>(::nfs::str::Length(prefix));
        if (::nfs::Named<CompareN78bb00Fn>(&::nfs::str::CompareNoCaseN)(name, prefix,
                                                         length) == 0 &&
            ::nfs::CodeAt<Find78bb00Fn>(0x00460f20u)(name + length, 0x20) ==
                nullptr) {
            return 1u;
        }
    }
    if (kind != nullptr &&
        ::nfs::Named<Compare78bb00Fn>(&::nfs::str::Compare)(
            kind, reinterpret_cast<const char*>(NFS_AT(rdata_008B68B4))) == 0) {
        return 1u;
    }
    return 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078bb00, nfs::net::IsReserved_78bb00);
NFS_DIAGNOSTIC_CODE(0x0078bb00, nfs::net::IsReserved_78bb00);
