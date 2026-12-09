#include "game/net/accounts/persona_record_cache.h"
#include "game/net/rooms/lobbycore.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* NFS_THISCALL Construct_51a2f0(void* self);
}  // namespace nfs::net



// PostReport, zFe2.obj.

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

}  // namespace

// 0x0058E3E0, 167 bytes. Posts a user request and a rank report: a
// 0x224-byte query built on the stack (0x51a2f0) is posted by the
// connection singleton (0x796d30, 0x799c10 with 0, 0); the lobby
// singleton (0x794f80) sends the report with callback 0x57D6F0 and self
// (0x79d550). A refused report (answer 0) sets the game's +0x134 block:
// +0x6C keeps the old +0x68 (game +0x19C), +0x68 becomes 5 and +0x48 is
// cleared. The query is
// destroyed (0x527f80). Thiscall, bare `ret`.
void NFS_THISCALL PostReport_58e3e0(void* self) {
    using BuildFn = void* NFS_THISCALL(void*);
    using SingletonFn = void*();
    alignas(4) unsigned char query[0x224];
    ::nfs::Named<BuildFn>(&::nfs::net::Construct_51a2f0)(query);
    PersonaRecordCache::RequestSelfReply(
        static_cast<PersonaRecordCache::Storage*>(
            ::nfs::CodeAt<SingletonFn>(0x00796d30u)()),
        query, nullptr, nullptr);
    if (::nfs::net::LobbyCore::ReportRaceRank(::nfs::net::LobbyCore::Global(),
        CodeAddress(0x0057d6f0u), reinterpret_cast<unsigned>(self)) == 0) {
        unsigned char* const block =
            static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
        At<unsigned>(block, 0x6c) = At<unsigned>(block, 0x68);
        At<unsigned>(block, 0x68) = 5;
        At<unsigned>(block, 0x48) = 0;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0058e3e0, nfs::net::PostReport_58e3e0);
NFS_DIAGNOSTIC_CODE(0x0058e3e0, nfs::net::PostReport_58e3e0);
