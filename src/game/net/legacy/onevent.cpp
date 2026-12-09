#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// OnEvent, EA library unit 24.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0083CFB0, 84 bytes. Event callback next to 0x0083D780 (its caller
// 0x0083D010 registers it); the first word is not read. An event with a
// non-zero +0x0C is posted to the stream's handler at +0x20 (cdecl, three
// words: stream, record, +0x24) as the 0x18-byte record {0, stream+0x04,
// event+0x08, event+0x0C, event+0x10, -}, and the stream's state +0x28
// and byte +0x2C are cleared. The sixth word is unwritten by the original
// (frame slot esp+0x1C); it is zeroed here. cdecl, `ret`; eax is the
// event on the early exit and the handler's answer after.
struct EventRecord_83cfb0 {
    unsigned zero;
    unsigned owner;
    unsigned tag;
    unsigned code;
    unsigned value;
    unsigned spare;
};
static_assert(sizeof(EventRecord_83cfb0) == 0x18, "record spans 0x18");

using Post83cfb0Fn = int(void* stream, EventRecord_83cfb0* record,
                         unsigned context);

int OnEvent_83cfb0(unsigned /*unused*/, void* event, void* stream) {
    const unsigned code = At<unsigned>(event, 0xc);
    if (code == 0u) {
        return static_cast<int>(reinterpret_cast<unsigned>(event));
    }
    EventRecord_83cfb0 record;
    record.zero = 0u;
    record.owner = At<unsigned>(stream, 0x4);
    record.tag = At<unsigned>(event, 0x8);
    record.code = code;
    record.value = At<unsigned>(event, 0x10);
    record.spare = 0u;
    const int answer = At<Post83cfb0Fn*>(stream, 0x20)(
        stream, &record, At<unsigned>(stream, 0x24));
    At<int>(stream, 0x28) = 0;
    At<unsigned char>(stream, 0x2c) = 0u;
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083cfb0, nfs::net::OnEvent_83cfb0);
NFS_DIAGNOSTIC_CODE(0x0083cfb0, nfs::net::OnEvent_83cfb0);
