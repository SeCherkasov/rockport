#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::sweep18 {
}  // namespace nfs::sweep18



// ShowTerms, EA library unit 01.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x0083A670: cdecl, two words -- the named field of a text record.

}  // namespace
// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.

// 0x00840C60: cdecl, two words -- the channel's record of a tag, or null.
using Record796520Fn = void*(void* channel, unsigned tag);
// 0x0083B210: cdecl, four words -- copies a field's text, or the fallback.
// 0x0053A340: cdecl, five words; the last two are a double's halves.
using Show796520Fn = void(const char* text, unsigned key, int zero,
                          unsigned low, unsigned high);

// 0x00796520, 112 bytes. Copies the "TOSAC_URL" field of the 'conf' record
// of the lobby's channel (+0x38, 0x00840C60) into a 0x100-byte buffer
// (0x0083B210, 0xFF bytes, fallback 0x00890978), left empty without a
// channel or record, and hands it to 0x0053A340 with the key 0x780207CA,
// 0 and the double 0x417B26019016A670. Cdecl, bare `ret`.
void ShowTerms_796520() {
    char text[0x100];
    char* const lobby = reinterpret_cast<char*>(::nfs::net::LobbyCore::Global());
    void* const channel = At<void*>(lobby, 0x38);
    void* record = nullptr;
    if (channel != nullptr) {
        record = ::nfs::Named<Record796520Fn>(&::nfs::net::FieldForTag_840c60)(channel,
                                                            0x636f6e66u);
    }
    text[0] = 0;
    if (record != nullptr) {
        void* const field = static_cast<void*>(const_cast<char*>(::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(record), reinterpret_cast<const char*>(NFS_AT(rdata_008B6EC0)))));
        ::nfs::net::ParameterValueReader::Read(
            static_cast<const char*>(field),
            text,
            0xff,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }
    ::nfs::CodeAt<Show796520Fn>(0x0053a340u)(text, 0x780207cau, 0,
                                             0x9016a670u, 0x417b2601u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00796520, nfs::frontend::ShowTerms_796520);
NFS_DIAGNOSTIC_CODE(0x00796520, nfs::frontend::ShowTerms_796520);
