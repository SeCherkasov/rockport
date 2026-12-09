#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep09 {
long double NFS_THISCALL BlendByFlag_5ddec0(void* self);
}  // namespace nfs::sweep09



// OnlineManager, zWorld.obj.

// 0x00755140 -- one step of the band around 0x00754CF0, reached from four
// places (0x006119F0, 0x00638320, 0x0063BFA0, 0x00758B30).
//
// It takes a record out of the table at 0x0091E000 by index (0x005DBED0 is
// `imul eax,0x194; lea eax,[eax+ecx+0x18]; ret 0x4` -- a 0x194-byte stride),
// asks the object which holder that record belongs to (0x00735AE0), and then
// answers a flag that says whether the holder is busy:
//
//   * mode 0, 4, 5 or 6 -- busy;
//   * mode 3 -- busy;
//   * the global at 0x009B0FA0 at six or above and a mode below two -- busy;
//   * otherwise not busy, and if the holder is the one the object already has
//     at +0x4 the body hands the three trailing arguments to 0x00754CF0 and
//     calls itself busy afterwards.
//
// The mode tests are written out twice by the original (0x0075516F against 4,
// 6, 0, 5, then 0x00755189 against 3) and both arms set the same byte; they
// are kept apart here because that is how the original decides them.
//
// The tail publishes two numbers into the object, and both are timing rather
// than geometry: +0x108 is a count taken through _ftol from 0x005DDEC0's
// answer, and +0x10C is either a flat 30 or, for the two trailing codes 8 and
// 9, a value built from the record's own float at +0x18.
//
// Everything the original hands to _ftol stays on the register stack from the
// first `fld`/`fild` to the last `fadd` -- there is no `fst` anywhere in it --
// so every intermediate here is `long double` and no rounding slot belongs in
// it. The one `fstp DWORD PTR [esi+0x10c]` at 0x00755287 is the store itself.

namespace nfs::net {

__attribute__((naked, noipa))
unsigned char NFS_THISCALL OnlineManager::ReadEntriesFlag(const OnlineManager*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(OnlineManager, hasEntries)) : "eax", "memory");
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL OnlineManager::ReadKindFiveFlag(const OnlineManager*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(OnlineManager, kindFiveMarked)) : "eax", "memory");
}

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x005DBED0 -- `ret 0x4`, the table in ecx.
using RecordAtFn = void* NFS_THISCALL(void* table, int index);

// 0x00735AE0 -- `ret 0x4`, the object in ecx.
using HolderOfFn = void* NFS_THISCALL(void* self, void* record);

// 0x00754CF0 -- `ret 0xC`, the holder in ecx.
using EngageFn = void NFS_THISCALL(void* holder, int first, int second,
                                   int code);

// 0x007350A0 -- `ret 0x8`, the holder in ecx.
using ReleaseFn = void NFS_THISCALL(void* holder, int first, int second);

// 0x005DDEC0 -- bare `ret`, the sub-object in ecx, the answer left on the
// register stack by `fadd` or `fld` with nothing after it. The caller's very
// next instruction is `fadd`, so the answer is used at full width.
using ElapsedFn = long double NFS_THISCALL(void* self);

}  // namespace

// 0x00755140, 344 bytes. thiscall, `ret 0x10` -- four stack arguments, the
// object in ecx (`mov esi,ecx`). The answer is the byte the body keeps in the
// incoming slot of the first argument (`mov al,BYTE PTR [esp+0x14]`).
unsigned char NFS_THISCALL OnlineManager_FinishDriver(void* self, int index, int first,
                                       int second, int code) {
    auto* const online_manager = static_cast<::nfs::net::OnlineManager*>(self);
    void* const record = ::nfs::CodeAt<RecordAtFn>(0x005dbed0u)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), index);
    void* const holder =
        ::nfs::CodeAt<HolderOfFn>(0x00735ae0u)(self, At<void*>(record, 0x8u));

    const int mode = static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1144;
    unsigned char busy;
    if (mode == 4 || mode == 6 || mode == 0 || mode == 5) {
        busy = 1u;
    } else if (mode == 3) {
        busy = 1u;
    } else if (static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) >= 6 && mode < 2) {
        busy = 1u;
    } else {
        busy = 0u;
        if (holder == online_manager->field_4) {
            ::nfs::CodeAt<EngageFn>(0x00754cf0u)(holder, first, second, code);
            busy = 1u;
            if (code == 0xb && static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_122c.halfwords[2] != 0u) {
                // The four slots at +0x8: every one that is set and is not
                // the holder just engaged is let go with (0, 0xC).
                for (unsigned slot = 0x8u; slot != 0x18u; slot += 4u) {
                    void* const other = ::nfs::race::RacerSlotAtByteOffset(self, slot - 8u);
                    if (other == nullptr || other == holder) {
                        continue;
                    }
                    ::nfs::CodeAt<ReleaseFn>(0x007350a0u)(other, 0, 0xc);
                }
            }
        }
    }

    const int stamp = online_manager->field_108;
    if (stamp != 0 && stamp != 0x7fffffff) {
        return busy;
    }

    long double count = ::nfs::Named<ElapsedFn>(&::nfs::sweep09::BlendByFlag_5ddec0)(
        static_cast<unsigned char*>(record) + 0x14cu);
    count = count + online_manager->field_38;
    count = count * Global<const float>(NFS_AT(sharedFloat4000));
    count = count + Global<const float>(NFS_AT(sharedGeneralHalf));
    online_manager->field_108 = ::nfs::math::IntegerConversion::ToInt32(count);

    if (code != 8 && code != 9) {
        // `mov DWORD PTR [esi+0x10c],0x41f00000` -- thirty, written as a word
        // because the value is a literal; the four bytes are the same.
        online_manager->field_10c = 30.0f;
        return busy;
    }

    long double span = At<float>(record, 0x18u);
    span = span * Global<const float>(NFS_AT(rdata_008B2F20));
    // `fsubr` -- the cell is the left operand.
    span = Global<const float>(NFS_AT(sharedFloat6)) - span;
    long double steps = static_cast<long double>(::nfs::math::IntegerConversion::ToInt32(span));
    steps = steps + Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    steps = steps * Global<const float>(NFS_AT(earlySharedFloatTen));
    online_manager->field_10c = static_cast<float>(steps);
    return busy;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00755140, nfs::net::OnlineManager_FinishDriver);
NFS_DIAGNOSTIC_CODE(0x00755140, nfs::net::OnlineManager_FinishDriver);

NFS_BIND_CODE(0x007357a0, nfs::net::OnlineManager::ReadEntriesFlag);
NFS_DIAGNOSTIC_CODE(0x007357a0, nfs::net::OnlineManager::ReadEntriesFlag);

NFS_BIND_CODE(0x00736190, nfs::net::OnlineManager::ReadKindFiveFlag);
NFS_DIAGNOSTIC_CODE(0x00736190, nfs::net::OnlineManager::ReadKindFiveFlag);
