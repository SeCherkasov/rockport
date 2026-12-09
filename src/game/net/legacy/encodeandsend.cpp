#include "game/net/sessions/online_manager_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/exit_registry.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void SplitStreamIntoPackets_794180(int channel, void* source, void* list);
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net



// 0x0079FCB0 -- put one word on the wire: write it into a 1032-byte bit
// builder, let the collector at 0x009B0FA0 finish the builder off, cut the
// result into packets with 0x00794180, and send every packet that the record
// table agrees to.
//
// cdecl, plain `ret` at 0x0079FEA6, two stack arguments: an entry index at
// [ebp+0x8] and the word at [ebp+0xC]. The frame is aligned (`and esp,-8`),
// so the original reaches its arguments through ebp and its locals through esp.
//
// -- the SEH frame ---------------------------------------------------------
//
// The MSVC exception prologue (`push -1`, the scope table at 0x008828DB, the
// old `fs:0`) and the try level lowered to nought at 0x0079FD36 are not
// reproduced: the module is built `-fno-exceptions`. The frame is there to
// destroy the builder while unwinding, and the normal path destroys nothing
// either. The byte the original sets at builder+0x408 (0x0079FCF9) is the
// compiler's record that the builder was constructed; it is written here for
// the sake of the bytes, exactly as `Publish_7a0eb0` writes it.
//
// -- the shape --------------------------------------------------------------
//
//   builder[0] = 0, builder+0x400 = 0, builder+0x404 = 0, builder+0x408 = 1
//   0x0078A310(builder, word, 0x20)     write the word, thiscall, `ret 8`
//   0x00741690(word, builder) on 0x009B0FA0   thiscall, `ret 8`
//   0x00794180(1, builder, list)        cut it into packets
//   for each packet: pick the record, and send when it is willing
//
// The list head is two pointers that start out pointing at themselves, so an
// empty answer ends the loop before it begins. The unlinking reads the head's
// forward link afresh each turn rather than trusting the node in hand.
//
// -- the record table -------------------------------------------------------
//
// 0x0079F090 -- a function-scope static at 0x009B9D14, four words and a byte,
// zeroed on first use behind bit 0 of 0x009B9D28 and handed to the CRT's
// teardown list as 0x0088F110 -- is inlined here by the original, so it is
// inlined here too: calling our own copy of 0x0079F090 would be a call the
// original does not make. The flag is set before the fields it guards are
// zeroed, which is what 0x0079F090 does as well.
//
// 0x0078C380 answers the record for the index, or null. Only a record whose
// word at +0x88 is 3 is sent to; the target is the word at +0x9C.
//
// -- the byte count ---------------------------------------------------------
//
// The packet carries its length in bits at +0x400, and the original turns it
// into bytes the long way: `fild` the count, `fmul` by 0.125 (0x00890F14),
// `fst` a float copy of the product at [esp+0x18] -- keeping the wide value on
// the register stack -- truncate the wide one through the CRT's `_ftol`, and
// compare the truncated value back against the *rounded* copy. When it fell
// short, 1.0 (0x0089096C) is added and the sum truncated again. That is a
// ceiling, and the two widths are written out separately here because the
// original genuinely uses both: the truncation sees the eighty-bit product and
// the comparison sees the four-byte slot.
//
// The comparison at 0x0079FDEF is `test ah,0x5` with `jp`, so "greater",
// "equal" and "unordered" all skip the add: plain `truncated < rounded` in
// C++, which is false on a not-a-number and skips it too.
//
// The message handed to 0x0083F5D0 is the byte count as a word, the byte 5,
// and then the packet's own bytes -- copied with the dword-then-tail run the
// original writes as two `rep movs`. The word is stored *after* the copy, as
// the original stores it (0x0079FE23), and the byte 5 before it (0x0079FE0C).

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC1BD and 0x007EC1C8 -- `add ecx,4; push ecx; call <import>; ret`.
// thiscall, no stack words. Ours: SystemMutex::Lock / SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through the game's own
// import slots, so that `make consts` sees the same addresses on both sides.
using InterlockedFn = long NFS_STDCALL(long* counter);

constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);

void TakeGuard() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void DropGuard() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}


// 0x0079F090's static, reached the way the original reaches it: inlined.
void* RecordTable() {
    constexpr auto kBase = NFS_DATA_LOCATION(bss_009B9D14);
    constexpr auto kFlag = NFS_DATA_LOCATION(bss_009B9D28);
    if ((Global<unsigned char>(NFS_LOCATION_ADDRESS(kFlag)) & 1u) == 0u) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kFlag)) |= 1u;
        NFS_OBJ(bss_009B9D14, .field_00) = nullptr;
        NFS_OBJ(bss_009B9D14, .field_04) = nullptr;
        NFS_OBJ(bss_009B9D14, .field_08) = nullptr;
        NFS_OBJ(bss_009B9D14, .field_0C) = 0u;
        NFS_OBJ(bss_009B9D14, .field_10) = 0u;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            CodeAddress<void (*)()>(0x0088f110u));
    }
    return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kBase));
}

}  // namespace

void EncodeAndSend_79fcb0(int index, unsigned word) {
    BitStreamRecord builder;

    builder.payload[0] = 0u;
    builder.field_400 = 0u;
    builder.field_404 = 0u;
    builder.field_408 = 1u;

    ::nfs::net::BitStreamRecord::Write(
        &builder, word, 0x20);
    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, void*)>(0x00741690u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), word, &builder);

    void* list[2];
    list[0] = &list[0];
    list[1] = &list[0];

    ::nfs::Named<void(int, void*, void*)>(&::nfs::net::SplitStreamIntoPackets_794180)(1, &builder, &list[0]);

    void** held = static_cast<void**>(list[0]);
    while (held != reinterpret_cast<void**>(&list[0])) {
        unsigned char* const packet =
            reinterpret_cast<unsigned char*>(held) + 0x0c;

        void* const record =
            ::nfs::Named<void* NFS_THISCALL(void*, int)>(&::nfs::net::Entry_78c380)(
                RecordTable(), index);

        if (record != nullptr && At<int>(record, 0x88) == 3) {
            const long double scaled =
                static_cast<long double>(At<int>(packet, 0x400)) * 0.125f;
            volatile float slot = static_cast<float>(scaled);
            const float rounded = slot;

            int bytes = ::nfs::math::IntegerConversion::ToInt32(scaled);
            if (static_cast<long double>(bytes) < rounded) {
                bytes = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(bytes) +
                                           1.0f);
            }

            void* const target = At<void*>(record, 0x9c);

            alignas(4) unsigned char message[0x214];
            message[2] = 5u;
            ::nfs::CopyBlock(message + 4, packet,
                             static_cast<unsigned>(bytes));
            At<unsigned short>(message, 0) =
                static_cast<unsigned short>(bytes);

            TakeGuard();
            ::nfs::CodeAt<void(void*, void*, int)>(0x0083f5d0u)(target, message,
                                                                1);
            DropGuard();
        }

        void** const first = static_cast<void**>(list[0]);
        void** const next = static_cast<void**>(first[0]);
        void** const previous = static_cast<void**>(first[1]);
        previous[0] = next;
        next[1] = previous;

        if (held != nullptr) {
            ::nfs::memory::runtime::Release(held);
        }
        held = static_cast<void**>(list[0]);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079fcb0, nfs::net::EncodeAndSend_79fcb0);
NFS_DIAGNOSTIC_CODE(0x0079fcb0, nfs::net::EncodeAndSend_79fcb0);
