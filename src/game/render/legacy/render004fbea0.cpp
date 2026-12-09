#include "game/render/lighting/sun_resources.h"
#include "game/world/weather/time_of_day.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// Render bodies of zEcstasy.obj, wave 2, second file.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00652B00 and 0x004655F0 (Heap_Free): cdecl, one word.
using FreeFn = void* (void* block);

// Unlinks a two-word node (next at +0x0, prev at +0x4) the way the original
// does: prev's next becomes next, next's prev becomes prev.
inline void Unlink(void* node) {
    void* const next = At<void*>(node, 0x0u);
    void* const prev = At<void*>(node, 0x4u);
    At<void*>(prev, 0x0u) = next;
    At<void*>(next, 0x4u) = prev;
}

}  // namespace

// The original kind selector submits a flag but has no active provider.
__attribute__((naked, noipa)) static int QueryKindFlag(int) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

// 0x004FCC80, 52 bytes. A switch on +0x4 (table at 0x004FCCB4, index bytes
// at 0x004FCCBC): kinds 2, 5, 7 and 9 pass 1 to 0x00733AD0, every other
// kind (outside 1..9 too) passes 0; the callee's eax is the answer.
// Thiscall, bare `ret`.
int NFS_THISCALL KindFlag_4fcc80(void* self) {
    switch (At<int>(self, 0x4u)) {
    case 2:
    case 5:
    case 7:
    case 9:
        return QueryKindFlag(1);
    default:
        return QueryKindFlag(0);
    }
}

// 0x00460BF0, bStringHash: cdecl.
using Hash4fd430Fn = unsigned(const char* text);

// 0x004FD430, 52 bytes. Selects the sun: the hash of "MIDDAY" (0x00899D8C),
// replaced by the hash of "SUNSET" (0x00899D84) when the time of day is 1,
// goes to SetCurrentSunInfo. Cdecl, bare `ret`.
void SelectSun_4fd430() {
    unsigned hash = ::nfs::Named<Hash4fd430Fn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_00899D8C)));
    if (::nfs::world::TimeOfDay::Current() == 1) {
        hash = ::nfs::Named<Hash4fd430Fn>(&::nfs::str::Hash)(
            reinterpret_cast<const char*>(NFS_AT(rdata_00899D84)));
    }
    SunResources::SelectCurrent(hash);
}

// 0x004FCFF0, 51 bytes. Looks `key` up in the table [[+0x14]+0x74] of
// [+0x18] eight-byte records through 0x004FB210 and answers the record's
// +0x4 word; 0 when the owner, the table or the record is missing.
// Thiscall, `ret 0x4`.
unsigned NFS_THISCALL FindValue_4fcff0(void* self, unsigned key) {
    void* const owner = At<void*>(self, 0x14u);
    if (owner == nullptr) {
        return 0;
    }
    void* const table = At<void*>(owner, 0x74u);
    if (table == nullptr) {
        return 0;
    }
    void* const record = ::nfs::file::SortedRecordTable::FindFirst(
        key, table, At<int>(self, 0x18u), 0u, 8u);
    if (record == nullptr) {
        return 0;
    }
    return At<unsigned>(record, 0x4u);
}

// 0x004FB460, 49 bytes. Unless byte +0xE of `pack` is set, looks `key` up
// in its table +0x24 of [+0x28] records of 0x18 bytes through 0x004FB210
// and answers the record; null otherwise. Stdcall, `ret 0x8`.
void* NFS_STDCALL FindEntry_4fb460(unsigned key, void* pack) {
    if (At<unsigned char>(pack, 0xeu) != 0) {
        return nullptr;
    }
    void* const table = At<void*>(pack, 0x24u);
    if (table == nullptr) {
        return nullptr;
    }
    return ::nfs::file::SortedRecordTable::FindFirst(
        key, table, At<int>(pack, 0x28u), 0u, 0x18u);
}

// Slot +0x4 of the object: its deleting destructor, thiscall, one word.
using Delete504350Fn = void NFS_THISCALL(void* object, int flags);

// 0x00504350 unlinks each object and invokes its deleting slot +0x4 with 1.
// The receiver is the sentinel; thiscall, bare `ret`.
void NFS_THISCALL DrainDelete_504350(void* self) {
    while (At<void*>(self, 0x0u) != self) {
        void* const node = At<void*>(self, 0x0u);
        Unlink(node);
        const unsigned object = reinterpret_cast<unsigned>(node) - 4u;
        if (object != 0u) {
            void* const body = reinterpret_cast<void*>(object);
            Slot<Delete504350Fn>(body, 0x4u)(body, 1);
        }
    }
}

// 0x004FCFC0, 44 bytes. As 0x004FCFF0, but answers the record itself.
// Thiscall, `ret 0x4`.
void* NFS_THISCALL FindRecord_4fcfc0(void* self, unsigned key) {
    void* const owner = At<void*>(self, 0x14u);
    if (owner == nullptr) {
        return nullptr;
    }
    void* const table = At<void*>(owner, 0x74u);
    if (table == nullptr) {
        return nullptr;
    }
    return ::nfs::file::SortedRecordTable::FindFirst(
        key, table, At<int>(self, 0x18u), 0u, 8u);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fcc80, nfs::render::KindFlag_4fcc80);
NFS_DIAGNOSTIC_CODE(0x004fcc80, nfs::render::KindFlag_4fcc80);
NFS_BIND_CODE(0x004fd430, nfs::render::SelectSun_4fd430);
NFS_DIAGNOSTIC_CODE(0x004fd430, nfs::render::SelectSun_4fd430);
NFS_BIND_CODE(0x004fcff0, nfs::render::FindValue_4fcff0);
NFS_DIAGNOSTIC_CODE(0x004fcff0, nfs::render::FindValue_4fcff0);
NFS_BIND_CODE(0x004fb460, nfs::render::FindEntry_4fb460);
NFS_DIAGNOSTIC_CODE(0x004fb460, nfs::render::FindEntry_4fb460);
NFS_BIND_CODE(0x00504350, nfs::render::DrainDelete_504350);
NFS_DIAGNOSTIC_CODE(0x00504350, nfs::render::DrainDelete_504350);
NFS_BIND_CODE(0x004fcfc0, nfs::render::FindRecord_4fcfc0);
NFS_DIAGNOSTIC_CODE(0x004fcfc0, nfs::render::FindRecord_4fcfc0);
