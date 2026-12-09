#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// IsLastEvent, zFe2.obj.

namespace nfs::frontend {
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

// 0x0058EE30, 142 bytes. Answers true when no startup race is set in the
// race database [0x91e004] (0x5dca00 answers null; a null database answers
// false), bit 0 of +0x12C of [0x91cf90] is set, the argument is 1, the
// player car database [[0x91cf90]+0x10]+0x414 has exactly one idle entry
// (0x5811a0) and the career record of the current car +0xA8 (0x56ecc0,
// then 0x56f120 by byte +0x11) has byte +3 equal to byte +2 less one. Both
// lookups take the database in ecx, as MSVC carried it past 0x5811a0. The
// lea-then-test null guards (0x0058EE6D, 0x0058EE87) are kept.
// Cdecl, one stack word, bare ret.
bool IsLastEvent_58ee30(int kind) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    void* const races = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    bool fresh = false;
    if (races != nullptr &&
        ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(races)) == nullptr) {
        fresh = true;
    }
    void* const context = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(context, 0x12c) & 1) == 0 || !fresh ||
        kind != 1) {
        return false;
    }
    unsigned char* const owner = At<unsigned char*>(context, 0x10);
    unsigned char* const database = ::nfs::Opaque(owner + 0x414);
    if (database == nullptr) {
        return false;
    }
    if (reinterpret_cast<FEPlayerCarDB*>(database)->CountIdleCareerRows() != 1 || owner == nullptr) {
        return false;
    }
    unsigned char* const handle = ::nfs::Opaque(owner + 0xa8);
    if (handle == nullptr) {
        return false;
    }
    void* const car = CodeAt<RecordFn>(0x0056ecc0u)(
        database, At<unsigned>(handle, 0x0));
    if (car == nullptr || At<int>(car, 0x0) == -1) {
        return false;
    }
    void* const career = ::nfs::CodeAt<RecordFn>(0x0056f120u)(
        database, At<unsigned char>(car, 0x11));
    if (career == nullptr) {
        return false;
    }
    return static_cast<int>(At<signed char>(career, 0x3)) ==
           static_cast<int>(At<unsigned char>(career, 0x2)) - 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058ee30, nfs::frontend::IsLastEvent_58ee30);
NFS_DIAGNOSTIC_CODE(0x0058ee30, nfs::frontend::IsLastEvent_58ee30);
