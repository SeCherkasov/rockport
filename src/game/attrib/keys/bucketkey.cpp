#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"

namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x004554A0 and 0x004554C0: the key held in a bucket named by its index, or
// null when the bucket is free. No bounds check: the caller has one.
unsigned NFS_THISCALL BucketKey(const ::nfs::attrib::IndexTable* table,
                                unsigned index) {
    ::nfs::attrib::IndexEntry* const entry = &table->entries[index];
    if (entry->payload == reinterpret_cast<unsigned>(entry)) {
        return 0u;
    }
    return entry->key;
}

// ---------------------------------------------------------------------------
// 0x004539A0 and 0x00453EC0: the remainder of a rotated word. The shift is
// masked the way the hardware masks it, so a shift of zero answers the value
// itself rather than being undefined.
unsigned RotateThenMod(unsigned value, unsigned divisor, unsigned shift) {
    const unsigned high = value >> ((32u - shift) & 31u);
    const unsigned low = value << (shift & 31u);
    return (high | low) % divisor;
}

// ---------------------------------------------------------------------------
// 0x004557B0 and 0x00456160: the value under a cursor, when the cursor has one
// of its own and the index asked for is zero. A cursor with no value of its
// own hands the whole question to the general one at 0x00454C30.
void* NFS_THISCALL CursorValueOrZero(::nfs::attrib::EntryCursor* self,
                                     int index) {
    void* const value = At<void*>(self, 0xc);
    if (value == nullptr) {
        return ::nfs::attrib::CursorGetValuePtr(self, index);
    }
    return index != 0 ? nullptr : value;
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x004554a0, nfs::sweep25::BucketKey);
NFS_DIAGNOSTIC_CODE(0x004554a0, nfs::sweep25::BucketKey);
NFS_BIND_CODE(0x004554c0, nfs::sweep25::BucketKey);
NFS_DIAGNOSTIC_CODE(0x004554c0, nfs::sweep25::BucketKey);

NFS_BIND_CODE(0x004539a0, nfs::sweep25::RotateThenMod);
NFS_DIAGNOSTIC_CODE(0x004539a0, nfs::sweep25::RotateThenMod);
NFS_BIND_CODE(0x00453ec0, nfs::sweep25::RotateThenMod);
NFS_DIAGNOSTIC_CODE(0x00453ec0, nfs::sweep25::RotateThenMod);

NFS_BIND_CODE(0x004557b0, nfs::sweep25::CursorValueOrZero);
NFS_DIAGNOSTIC_CODE(0x004557b0, nfs::sweep25::CursorValueOrZero);
NFS_BIND_CODE(0x00456160, nfs::sweep25::CursorValueOrZero);
NFS_DIAGNOSTIC_CODE(0x00456160, nfs::sweep25::CursorValueOrZero);
