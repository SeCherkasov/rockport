#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL ReadSessionSettings_761950(void* self, unsigned index, unsigned value, void* stream);
void PostChunkedRecord_794b60();
void Publish_7921d0(int , void* record, int extra);
}  // namespace nfs::net


// 0x00797290 -- take three words off a stream, remember them, tell the session
// about them, and publish the event that says it happened.
//
// The record, the clamped field and the publisher are the ones telemetry.cpp
// describes; the tail here is the same shape as the Publish_793E40 family in
// that file, with mode three: the mode goes into the global at 0x009B41FC and
// then onto the wire as a plain word, and the record is published under kind
// 0x0B with the extra set.
//
// The three words go to 0x00905DD8, 0x00905DDC and 0x00905DE4. The original
// zeroes its one four-byte slot before each read and copies the answer out
// afterwards, so the three reads share a slot rather than having three; that
// is written out the same way here, because a read that leaves the slot alone
// would carry the previous word through when it fails.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using NoticeFn = void NFS_THISCALL(void* self, unsigned first, unsigned second,
                                   void* stream);
// 0x00794B60 -- cdecl, no arguments, plain `ret`; it carries an SEH frame of
// its own.
using SettleFn = void();
// 0x007921D0 -- cdecl, three arguments, plain `ret`. Restored in
// src/game/net/legacy/telemetry.cpp, which is why this is CodeAt.
using PublishFn = void(int kind, void* record, int extra);

struct Record : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record) == sizeof(::nfs::net::BitStreamRecord));

// The clamped field: `value - floor`, with value first pulled into
// [floor, ceiling]. The bit width lives at the triple's own address and the
// two ends four and eight bytes past it.
void WriteField(Record* record, int value, unsigned triple) {
    const int floor = Global<int>(triple + 4u);
    int chosen = value;
    if (chosen < floor) {
        chosen = floor;
    }
    const int ceiling = Global<int>(triple + 8u);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        record, static_cast<unsigned>(chosen - floor), Global<int>(triple));
}

unsigned TakeWord(void* stream) {
    unsigned slot = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &slot, 0x20);
    return slot;
}

}  // namespace

void ReadHeaderAndPublish_797290(void* stream) {
    const unsigned first = TakeWord(stream);
    const unsigned second = TakeWord(stream);
    const unsigned third = TakeWord(stream);

    if (second >= 4u) {
        return;
    }

    NFS_OBJ(data_00905DD8) = first;
    NFS_OBJ(data_00905DDC) = second;
    NFS_OBJ(data_00905DE4) = third;

    // The first argument is read back out of the global rather than reused,
    // exactly as the original reads it back at 0x007972EE.
    ::nfs::Named<NoticeFn>(&::nfs::net::ReadSessionSettings_761950)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)),
                                         NFS_OBJ(data_00905DDC), third,
                                         stream);
    ::nfs::Named<SettleFn>(&::nfs::net::PostChunkedRecord_794b60)();

    Record record;
    record.payload[0] = 0;
    record.field_400 = 0;
    record.field_404 = 0;
    Global<int>(NFS_AT(bss_009B41FC)) = 3;
    record.field_408 = 1;

    WriteField(&record, 0xb, NFS_ADDR(NFS_OBJ(bss_009B45A8, .bit_count)));
    ::nfs::net::BitStreamRecord::Write(&record, 3u, 0x20);
    ::nfs::Named<PublishFn>(&::nfs::net::Publish_7921d0)(0xb, &record, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00797290, nfs::net::ReadHeaderAndPublish_797290);
NFS_DIAGNOSTIC_CODE(0x00797290, nfs::net::ReadHeaderAndPublish_797290);
