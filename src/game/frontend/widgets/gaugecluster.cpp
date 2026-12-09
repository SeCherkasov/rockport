#include "game/frontend/widgets/tachometer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim { struct RegisteredInterface; }
namespace nfs::frontend {
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22



// 0x0059E9D0, 339 bytes. thiscall, `ret 0xC`, answers `this`; one caller,
// 0x005A6600 -- the same one that builds the speedometer group next door, and
// this is the same construction with a longer object and five nodes instead of
// four. nfs::frontend::ConstructSpeedometerGroup_59e7f0 in
// frontend/speedgroup.cpp is worth reading beside it.
//
//   +0x0000  the vtable, written twice -- 0x008A1E80 first and 0x008A2260
//            after the sub-object below is built, which is MSVC's base-then-
//            derived assignment and is kept in that order
//   +0x0008  a circular list, empty: both links point at +0x08 itself
//   +0x0010  the screen name, the same one the five lookups go through
//   +0x0018  2
//   +0x001C  three cleared words
//   +0x0028  a cleared byte
//   +0x0030  an eight-byte sub-object -- its own vtable and the container --
//            whose vtable is written three times for the same reason as above
//   +0x0038  two cleared words, cleared once before the lookups and once after
//   +0x0040  3rdPersonNeedle      +0x004C  Shift_light
//   +0x0044  TAC_Lines_7500       +0x0050  RPM_REDLINE
//   +0x0048  3rdPersonGear
//   +0x0054  three cleared words, then 1 at +0x60, a cleared byte at +0x64,
//            a cleared word at +0x68 and a cleared byte at +0x6C
//   +0x0070  taken off the needle node at the end: the word at +0x38 of
//            whatever the node keeps at its own +0x2C
//
// The registration is an insert into the caller's sorted map keyed by
// 0x00565190 -- a code address used as the key, not as a call -- with the
// sub-object at +0x30 as the value. The key is written as the number it is.
//
// The record is expanded twice: once under the hash of "GaugeCluster" and once
// under 0x045E9562, which is not in data/hash_names.txt and is therefore left
// as its number.
//
// The third argument is never read. The original takes it, `ret 0xC` removes
// it, and nothing in the body touches its slot. It is declared and left
// unnamed.
//
// The names are hashed by 0x005AF1C0, nfs::str::HashUpperUnsigned, and the
// nodes come back from 0x00524850, nfs::frontend::SelectByName, whose first
// argument is the name the lookup starts from -- not the group. 0x0058BBD0 is
// nfs::sweep22::ExpandRecord_58bbd0 and 0x005D7930 is nfs::stl::SortedInsert8.
// All four are ours, hence CodeAt throughout.
//
// The SEH frame -- `push -1; push 0x008731F3; push fs:0`, the object slot at
// [esp+0x10] and the trylevel walked 0 -> 1 -- is not reproduced.
//
// Subsystem: not proven, for the same reasons as the speedometer group next
// door. The single caller is not ours, this body is in no vtable, and of the
// four callees two are concentrators (string, stl) and one is itself in
// unknown/. One witness is not two.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kGroupName = NFS_DATA_LOCATION(rdata_008A2238);  // "GaugeCluster"
constexpr auto kNeedle = NFS_DATA_LOCATION(rdata_008A2228);     // "3rdPersonNeedle"
constexpr auto kRedline = NFS_DATA_LOCATION(rdata_008A221C);    // "RPM_REDLINE"
constexpr auto kShiftLight = NFS_DATA_LOCATION(rdata_008A2210); // "Shift_light"
constexpr auto kTacLines = NFS_DATA_LOCATION(rdata_008A2200);   // "TAC_Lines_7500"
constexpr auto kGear = NFS_DATA_LOCATION(rdata_008A21F0);       // "3rdPersonGear"

constexpr unsigned kSecondRecord = 0x045e9562u;

using HashFn = unsigned(const char* text);
using InsertFn = void* NFS_THISCALL(void* self, unsigned key,
                                    const void* value);
using ExpandFn = void* NFS_THISCALL(void* self, unsigned key);
using SelectFn = void*(const char* name, const void* key);

}  // namespace

// 0x0059E9D0.
void* NFS_THISCALL ConstructGaugeCluster_59e9d0(void* self, void* registry,
                                                const char* screen, void*) {
    unsigned char* const links = static_cast<unsigned char*>(self) + 0x08;
    unsigned char* const listener = static_cast<unsigned char*>(self) + 0x30;

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x08) = links;
    At<void*>(self, 0x0c) = links;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 2u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;

    At<unsigned>(listener, 0x00) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(listener, 0x04) = registry;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(registry, CodeAddress(0x00565190u),
                                         listener);
    At<unsigned>(listener, 0x00) = NFS_AT(rdata_008A02A0, 0x2c);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A2248, 0x18);
    At<unsigned>(listener, 0x00) = NFS_AT(rdata_008A2248);

    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x58) = 0;
    At<unsigned>(self, 0x5c) = 0;
    At<unsigned>(self, 0x60) = 1u;
    At<unsigned char>(self, 0x64) = 0;
    At<unsigned>(self, 0x68) = 0;
    At<unsigned char>(self, 0x6c) = 0;

    ::nfs::Named<ExpandFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kGroupName))));

    At<void*>(self, 0x40) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(
                    ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kNeedle)))));
    At<void*>(self, 0x50) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(
                    ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kRedline)))));
    At<void*>(self, 0x4c) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(
                    ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kShiftLight)))));
    At<void*>(self, 0x44) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(
                    ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kTacLines)))));
    At<void*>(self, 0x48) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, reinterpret_cast<const void*>(
                    ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kGear)))));

    ::nfs::Named<ExpandFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, kSecondRecord);

    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x70) =
        At<unsigned>(At<void*>(At<void*>(self, 0x40), 0x2c), 0x38);

    return self;
}

unsigned NFS_THISCALL SetGaugeClusterRpmLimits(sim::RegisteredInterface* listener,
                                              unsigned redlineWord, unsigned scaleWord) {
    constexpr unsigned listenerOffset = 0x30;
    static_assert(offsetof(Tachometer, redlineRpmWord) - listenerOffset == 0x28);
    static_assert(offsetof(Tachometer, scaleRpmWord) - listenerOffset == 0x2c);
    auto* const owner = reinterpret_cast<volatile Tachometer*>(
        reinterpret_cast<unsigned char*>(listener) - listenerOffset);
    asm volatile("" : "+r"(redlineWord), "+r"(scaleWord) : : "memory");
    owner->redlineRpmWord = redlineWord;
    owner->scaleRpmWord = scaleWord;
    return redlineWord;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059e9d0, nfs::frontend::ConstructGaugeCluster_59e9d0);
NFS_DIAGNOSTIC_CODE(0x0059e9d0, nfs::frontend::ConstructGaugeCluster_59e9d0);
NFS_BIND_CODE(0x0059eb40, nfs::frontend::SetGaugeClusterRpmLimits);
NFS_DIAGNOSTIC_CODE(0x0059eb40, nfs::frontend::SetGaugeClusterRpmLimits);
