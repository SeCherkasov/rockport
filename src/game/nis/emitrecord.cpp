#include "game/message/events/arena_storage.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Sixteen bytes are taken off the end of an arena and made into a record. The
// cursor moves on whether or not there was any room left, which is what the
// original does: it writes the new cursor before it tests the old one. The
// number is read out of the argument before the record is written into, and
// that order is the original's too.
template <auto Cursor, auto Vtable>
void* EmitRecord(void* source) {
    unsigned char* slot = *reinterpret_cast<unsigned char**>(Cursor.Address());
    *reinterpret_cast<unsigned char**>(Cursor.Address()) = slot + 0x10;
    if (slot == nullptr) {
        return slot;
    }
    float value = At<float>(source, 4);
    At<unsigned>(slot, 4) = 0x10u;
    At<float>(slot, 8) = value;
    At<unsigned>(slot, 0) = Vtable.Address();
    return slot;
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x0062dec0, nfs::shape10::EmitRecord<::nfs::message::kEventArenaCursor, NFS_COPY_LOCATION(rdata_008A6F44, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x0062dec0, nfs::shape10::EmitRecord<::nfs::message::kEventArenaCursor, NFS_COPY_LOCATION(rdata_008A6F44, 0xc)>);

}  // namespace
