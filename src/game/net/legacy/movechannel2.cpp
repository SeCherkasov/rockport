#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
void Update_8450a0(void* session, int key, int value, int extra);
}  // namespace nfs::sweep49



// The 'room' message of the link (the pump 0x008419B0 hands it over): it
// reads the identities and counts out of the text and, on a new identity,
// moves the link through 0x00853180. Belongs next to net/movechannel.cpp.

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

// 0x0083A670 -- the field of that name in the message text, cdecl.
// 0x0083ABC0 -- the field as an integer, or the fallback, cdecl.
using Int8541e0Fn = int(const char* field, int fallback);
// 0x0083B210 -- the field as text into a bounded buffer, cdecl.
// 0x008450A0 -- cdecl, four words.
using Publish8541e0Fn = void(void* link, int first, int second, int third);

}  // namespace

// 0x00853180 -- the link in esi and three words in eax, edx and ecx, then
// two cdecl words (the name and the flags), bare `ret`; its answer is not
// read at 0x008542FE.
NFS_PASS_EAX_ECX_EDX_ESI_STACK_CDECL_R(
    2, int, Move_853180Call,
    ([[maybe_unused]] const char* name, [[maybe_unused]] unsigned flags,
     [[maybe_unused]] int first, [[maybe_unused]] int third,
     [[maybe_unused]] int second, [[maybe_unused]] void* link),
    0x00853180u)

namespace {

inline const char* Field_8541e0(const char* text, unsigned name) {
    return ::nfs::net::ParameterLookup::Find(
        text, reinterpret_cast<const char*>(name));
}

inline int Int_8541e0(const char* text, unsigned name, int fallback) {
    return ::nfs::Named<Int8541e0Fn>(&::nfs::str::ParseInt)(Field_8541e0(text, name),
                                                   fallback);
}

// 0x008541E0, 306 bytes. The link and the message text, cdecl, bare `ret`.
// 0x008541EC..0x00854252: an "LIDENT" (0x008B6ECC, fallback -1) that is
//   not negative publishes (0x008450A0) the link, it, "LCOUNT" (0x008C74C0,
//   fallback 0) and "LGCOUNT" (0x008C74C8, fallback -1); LGCOUNT is read
//   first.
// 0x00854255..0x008542AE: "IDENT" (0x008B6EB0, 0), "COUNT" (0x008B6EB8, 0)
//   and "GCOUNT" (0x008C74B8, -1); nothing more when IDENT equals +0x17E4.
// 0x008542B2..0x008542F9: "NAME" (0x008B4CBC) into a 0x24-byte buffer
//   (fallback "" at 0x00890978), "FLAGS" (0x008B6FB8, 0), and the link
//   moves (0x00853180). /GS frame.
}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
void Room_8541e0(void* link, const char* text) {
    const unsigned cookie = runtime::StackCookie::Capture();
    char name[0x24];
    const int last = Int_8541e0(text, NFS_AT(rdata_008B6ECC), -1);
    if (last >= 0) {
        const int lastGroup = Int_8541e0(text, NFS_AT(rdata_008C74C8), -1);
        const int lastCount = Int_8541e0(text, NFS_AT(rdata_008C74C0), 0);
        ::nfs::Named<Publish8541e0Fn>(&::nfs::sweep49::Update_8450a0)(link, last, lastCount,
                                                    lastGroup);
    }
    const int ident = Int_8541e0(text, NFS_AT(rdata_008B6EB0), 0);
    const int count = Int_8541e0(text, NFS_AT(rdata_008B6EB8), 0);
    const int group = Int_8541e0(text, NFS_AT(rdata_008C74B8), -1);
    if (ident != At<int>(link, 0x17e4)) {
        ::nfs::net::ParameterValueReader::Read(
            Field_8541e0(text, NFS_AT(nameFieldToken)),
            name,
            static_cast<int>(0x24u),
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        const unsigned flags = ::nfs::net::ParameterValueReader::ParseFlagMask(
            Field_8541e0(text, NFS_AT(rdata_008B6FB8)), 0u);
        Move_853180Call(name, flags, ident, group, count, link);
    }
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008541e0, nfs::net::Room_8541e0);
NFS_DIAGNOSTIC_CODE(0x008541e0, nfs::net::Room_8541e0);
