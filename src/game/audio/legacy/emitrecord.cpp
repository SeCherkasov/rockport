#include "game/message/events/arena_storage.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// How many records lie between the two ends, handed on with them. The original
// divides by multiplying, and the constant it multiplies by is not the same in
// both copies, so it stays a parameter rather than being turned back into a
// divisor.
template <unsigned Magic, unsigned Target>
unsigned SpanCount(unsigned char* first, unsigned char* last) {
    int difference = static_cast<int>(last - first);
    int high = static_cast<int>(
        (static_cast<long long>(static_cast<int>(Magic)) * difference) >> 32);
    high >>= 3;
    unsigned count = static_cast<unsigned>(high)
                     + (static_cast<unsigned>(high) >> 31);
    return CodeAt<unsigned(unsigned char*, unsigned char*, unsigned)>(
        Target)(first, last, count);
}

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

NFS_BIND_CODE(0x0062a8a0, nfs::shape10::EmitRecord<::nfs::message::kEventArenaCursor, NFS_COPY_LOCATION(rdata_008A67BC, 0x14)>);
NFS_DIAGNOSTIC_CODE(0x0062a8a0, nfs::shape10::EmitRecord<::nfs::message::kEventArenaCursor, NFS_COPY_LOCATION(rdata_008A67BC, 0x14)>);
NFS_BIND_CODE(0x00711900, nfs::shape10::SpanCount<0x2e8ba2e9u, 0x70fd80u>);
NFS_DIAGNOSTIC_CODE(0x00711900, nfs::shape10::SpanCount<0x2e8ba2e9u, 0x70fd80u>);

}  // namespace
