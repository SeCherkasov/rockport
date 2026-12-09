#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// FetchByte, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// 0x0048EB40: finds the record of a key, thiscall, `ret 0x4`.
using FindRecordFn = void* NFS_THISCALL(void* table, unsigned short key);
// Slot +0x3C of the owner: its record table, thiscall, no stack words.
using TableFn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x004A0640, 57 bytes. Finds `key` in the table of slot +0x3C through
// 0x0048EB40 and stores the low byte of the record's +0x4 word at `out`:
// true when both exist, false (al only) otherwise. Thiscall, `ret 0x8`.
bool NFS_THISCALL FetchByte_4a0640(void* self, unsigned short key,
                                   unsigned char* out) {
    void* const table = Slot<TableFn>(self, 0x3cu)(self);
    if (table == nullptr) {
        return false;
    }
    void* const record = ::nfs::CodeAt<FindRecordFn>(0x0048eb40u)(table, key);
    if (record == nullptr) {
        return false;
    }
    *out = static_cast<unsigned char>(At<unsigned>(record, 0x4u));
    return true;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a0640, nfs::audio::FetchByte_4a0640);
NFS_DIAGNOSTIC_CODE(0x004a0640, nfs::audio::FetchByte_4a0640);
