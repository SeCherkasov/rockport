#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// 0x006031F0 -- remember, on this session object, what the table at
// 0x0091E004 answers for a record's collection.
//
// The record carries its CollectionHandle four bytes in, the way every record
// of this band does (`add ecx,0x4` at 0x006031FE), and the key of that
// handle's collection is what the table is asked for. The answer is put at
// 0x1968 of the session and nowhere else.
//
// Thiscall, one stack argument, `ret 0x4`. The answer stays in eax at the
// return -- it is the same word that was just stored -- and its only caller,
// 0x00604ED0, tail-calls this and returns whatever it left, so it is handed
// back rather than thrown away.

namespace nfs::attrib {
namespace {

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00600A20, not restored. Thiscall, one stack argument, `ret 0x4`: a scan
// over the two counts at the front of the object at 0x0091E004.
using LookupFn = void* NFS_THISCALL(void* table, unsigned collection_key);

// Where the answer is kept, 0x0060320F.
inline constexpr unsigned kAnswerAt = 0x1968u;

}  // namespace

void* NFS_THISCALL GRaceStatus_SetRaceActivity(void* self, void* record) {
    CollectionHandle* const handle = reinterpret_cast<CollectionHandle*>(
        static_cast<unsigned char*>(record) + 4);

    void* const answer = reinterpret_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindByCollectionKey(HandleGetCollectionKey(handle));

    *reinterpret_cast<void**>(static_cast<unsigned char*>(self) + kAnswerAt) =
        answer;
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006031f0, nfs::attrib::GRaceStatus_SetRaceActivity);
NFS_DIAGNOSTIC_CODE(0x006031f0, nfs::attrib::GRaceStatus_SetRaceActivity);
