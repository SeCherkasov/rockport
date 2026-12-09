#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void BroadcastExcept_79feb0(int except, int , void* packet, int flag);
}  // namespace nfs::net



// PublishWord, EA library unit 02.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {
// The 0x40C-byte bit record the writer 0x0078A310 and the broadcaster
// 0x0079FF50 share (see net/telemetry.cpp): payload, write and read
// positions at +0x400/+0x404, an active byte at +0x408.
struct Record7a0060 : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record7a0060) == sizeof(::nfs::net::BitStreamRecord));
}  // namespace

namespace {
// 0x0079FEB0 -- cdecl, four stack words, bare `ret`; the second is unused.
using BroadcastExcept7a0910Fn = void(int except, int kind, void* record,
                                     int flag);

// Opens a record and writes the window every publisher starts with:
// max(mark, 0x009B46D8) clamped by 0x009B46DC, less 0x009B46D8, in
// 0x009B46D4 bits (see net/telemetry.cpp).
inline void OpenWindow7a0890(Record7a0060* record, int mark) {
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    int chosen = mark;
    if (floor > chosen) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        record, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
}
}  // namespace

// 0x007A0910, 149 bytes. Kind 0xA: the window, the word in 0x20 bits and
// the byte in one bit, broadcast to all but `except` with flag 1
// (0x0079FEB0). cdecl, bare `ret`.
void PublishWord_7a0910(int except, unsigned value, unsigned char bit) {
    Record7a0060 record;
    OpenWindow7a0890(&record, 0xa);
    ::nfs::net::BitStreamRecord::Write(&record, value, 0x20);
    ::nfs::net::BitStreamRecord::Write(&record, bit, 1);
    ::nfs::Named<BroadcastExcept7a0910Fn>(&::nfs::net::BroadcastExcept_79feb0)(except, 0xa, &record,
                                                        1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0910, nfs::net::PublishWord_7a0910);
NFS_DIAGNOSTIC_CODE(0x007a0910, nfs::net::PublishWord_7a0910);
