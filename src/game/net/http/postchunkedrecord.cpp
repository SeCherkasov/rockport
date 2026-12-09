#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/racers/racerslot.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void SplitStreamIntoPackets_794180(int channel, void* source, void* list);
}  // namespace nfs::net



// 0x00794B60 -- 395 bytes, cdecl, no arguments, bare `ret`, nothing in eax
// that anybody reads.
//
// Caller: 0x00797290.
//
// The head at 0x00794B66..0x00794B7B is the MSVC exception frame -- `push -1`,
// `push 0x008826FB`, the fs:0 chain -- and 0x00794BEA sets the try level back
// to zero. The module is built without exceptions, so only the path that does
// not throw is written here.
//
// Three objects live in the frame, and the disassembly pins each of them:
//
//   * a bit writer at esp+0x238, reset by the same four stores every writer in
//     this file gets -- byte zero at 0x00794B97, the two words at 0x00794B9F
//     and 0x00794BA6 (that is +0x400 and +0x404 from the writer's base) and
//     the flag byte at 0x00794BAD (+0x408);
//   * a list sentinel at esp+0x10, made to point at itself at 0x00794BD3 and
//     0x00794BD7;
//   * the record handed to the dispatcher, at esp+0x20. Its shape is read off
//     the callee rather than guessed: 0x0083F5D0 writes `DWORD PTR [edi]`,
//     reads `WORD PTR [edi+0x4]` as the length and `BYTE PTR [edi+0x6]` as the
//     kind. Here the length goes in at 0x00794C70 and the kind, 5, at
//     0x00794C59; the payload starts at esp+0x28, that is +8 into the record.
//
// The body:
//
//   1. 0x00794B84 reads the identifier once, out of ds:0x905DDC, and
//      0x00794BB5 writes all thirty-two of its bits into the writer.
//   2. 0x00794BC8 calls 0x00741690 -- thiscall, `ret 0x8` at 0x00741778, with
//      0x009B0FA0 in ecx -- handing it that same identifier and the writer.
//      It indexes a table at self+8 by the identifier and appends the rest of
//      the message.
//   3. 0x00794BF1 calls 0x00794180 (cdecl, three stack words, bare `ret` at
//      0x00794418), which cuts the writer into 0x418-byte nodes of 243 bytes
//      each and hangs them off the sentinel.
//   4. The loop at 0x00794C10 walks that list. For every node it works out how
//      many bytes the node holds, copies them into the record, and posts the
//      record; then it unlinks the node and frees it through the relay at
//      0x00652B00.
//
// The byte count is the part worth spelling out. `fild [ebx+0x40c]` takes the
// node's bit count -- the node is a writer of its own at +0x0C, so +0x40C is
// its position word -- and `fmul ds:0x890F14` scales it by 0.125. The product
// is left wide in st(0) and also written narrow to the frame by `fst` at
// 0x00794C1F, and the two are used for different things: 0x007C4B80 truncates
// the WIDE one, and the `fcom` at 0x00794C30 compares the truncated value
// against the NARROW one. Where truncation lost something the code adds the
// 1.0f at ds:0x89096C and truncates again -- a round up, spelled the long way.
// The comparison is `test ah,0x5` with `jp`, so the add happens on the single
// ordered "less" outcome and an unordered pair falls through it; `<` in C++
// answers the same on a NaN, so it is written plainly.
//
// The post at 0x00794C8D goes out under the guard at 0x009B42B8 with the
// counter at 0x009B42D4 stepped around it, and its owner comes from
// [ds:0x9B4218 + 0x9C], re-read every pass.

namespace nfs::net {
namespace {

using AppendFn = void NFS_THISCALL(void* self, unsigned slot, void* writer);
// 0x00794180 -- cdecl, three stack words, bare `ret`. Ours:
// nfs::net::SplitStreamIntoPackets_794180, in net/streampackets.cpp.
using SplitFn = void(int first, void* writer, void* list);
// 0x0083F5D0 -- cdecl, three stack words, bare `ret`, answers a byte count.
using PostFn = int(void* owner, void* records, int span);
// 0x007EC1BD / 0x007EC1C8 -- thiscall, no stack words. Ours:
// SystemMutex::Lock and SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// The two import slots the counter is stepped through.
using InterlockedFn = long NFS_STDCALL(long*);
// 0x00652B00 -- the relay onto the image's free(); cdecl, one stack word.
using FreeFn = void* (void*);

constexpr auto kIdentifier = NFS_DATA_LOCATION(data_00905DDC);
constexpr auto kAppendTarget = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kOwnerCell = NFS_DATA_LOCATION(bss_009B4218);
constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);
constexpr auto kEighth = NFS_DATA_LOCATION(earlySharedFloatOneEighth);   // 0.125f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);      // 1.0f

using BitWriter = BitStreamRecord;

// The record 0x0083F5D0 reads. The payload runs to where the writer starts in
// the original's frame, esp+0x238 less esp+0x28.
struct Record {
    unsigned link;
    unsigned short size;
    unsigned char kind;
    unsigned char pad;
    unsigned char payload[0x210];
};

struct ListLink {
    ListLink* next;
    ListLink* previous;
};

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

void PostChunkedRecord_794b60() {
    const unsigned identifier = Global<unsigned>(NFS_LOCATION_ADDRESS(kIdentifier));
    void* const appendTarget = reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kAppendTarget));
    if (::nfs::race::RacerSlotAtIndex(appendTarget, identifier) == nullptr) {
        return;
    }

    BitWriter writer;
    writer.payload[0] = 0;
    writer.field_400 = 0u;
    writer.field_404 = 0u;
    writer.field_408 = 1;

    ::nfs::net::BitStreamRecord::Write(&writer, identifier, 0x20);
    ::nfs::CodeAt<AppendFn>(0x00741690u)(
        appendTarget, identifier, &writer);

    ListLink list;
    list.next = &list;
    list.previous = &list;

    ::nfs::Named<SplitFn>(&::nfs::net::SplitStreamIntoPackets_794180)(1, &writer, &list);

    ListLink* node = list.next;
    if (node == &list) {
        return;
    }

    Record record;
    do {
        // The node carries a writer of its own at +0x0C, so +0x40C is that
        // writer's bit count.
        const long double scaled = static_cast<long double>(
                                       At<int>(node, 0x40c)) *
                                   Global<float>(NFS_LOCATION_ADDRESS(kEighth));
        // `fst DWORD PTR [esp+0x18]` -- the narrow copy the compare uses,
        // while st(0) stays wide for the truncation below it.
        volatile float slot = static_cast<float>(scaled);
        const float narrow = slot;

        long double rounded =
            static_cast<long double>(::nfs::math::IntegerConversion::ToInt32(scaled));
        if (rounded < narrow) {
            rounded += Global<float>(NFS_LOCATION_ADDRESS(kOne));
        }
        const int bytes = ::nfs::math::IntegerConversion::ToInt32(rounded);

        void* const owner =
            At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kOwnerCell)), 0x9c);

        record.kind = 5;
        ::nfs::CopyBlock(record.payload,
                         reinterpret_cast<unsigned char*>(node) + 0x0c,
                         static_cast<unsigned>(bytes));
        record.size = static_cast<unsigned short>(bytes);

        ::nfs::thread::SystemMutex::Lock(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
        ((&::nfs::platform::InterlockedIncrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));

        ::nfs::CodeAt<PostFn>(0x0083f5d0u)(owner, &record, 1);

        ((&::nfs::platform::InterlockedDecrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
        ::nfs::thread::SystemMutex::Unlock(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));

        // The unlink reads the head again rather than reusing the node in
        // ebx, exactly as 0x00794CAC..0x00794CB7 does.
        ListLink* const doomed = list.next;
        ListLink* const next = doomed->next;
        ListLink* const previous = doomed->previous;
        previous->next = next;
        next->previous = previous;

        if (node != nullptr) {
            ::nfs::memory::runtime::Release(node);
        }

        node = list.next;
    } while (node != &list);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00794b60, nfs::net::PostChunkedRecord_794b60);
NFS_DIAGNOSTIC_CODE(0x00794b60, nfs::net::PostChunkedRecord_794b60);
