#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// CachedByte, zEAXSound.obj.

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

// 0x004A12A0, 55 bytes. The byte +0x15, fetched once: while it is zero,
// the record of key 1 in the table of slot +0x3C (through 0x0048EB40)
// gives it the low byte of its +0x4 word. Answers the byte (al).
// Thiscall, bare `ret`.
unsigned char NFS_THISCALL CachedByte_4a12a0(void* self) {
    if (At<unsigned char>(self, 0x15u) == 0) {
        void* const table = Slot<TableFn>(self, 0x3cu)(self);
        if (table != nullptr) {
            void* const record =
                ::nfs::CodeAt<FindRecordFn>(0x0048eb40u)(table, 1);
            if (record != nullptr) {
                At<unsigned char>(self, 0x15u) =
                    static_cast<unsigned char>(At<unsigned>(record, 0x4u));
            }
        }
    }
    return At<unsigned char>(self, 0x15u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a12a0, nfs::audio::CachedByte_4a12a0);
NFS_DIAGNOSTIC_CODE(0x004a12a0, nfs::audio::CachedByte_4a12a0);
