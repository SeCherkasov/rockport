#include "core/hook.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/fepackage.h"
#include "core/original.h"
#include "game/frontend/legacy/costtostate.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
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



// Two more constructors of the family the factory at 0x005A6600 builds, kept
// together because both take the same shape and neither touches the list at
// +0x08 that their two siblings in radarpanelconstruct.cpp splice into.
//
// 0x0059D0C0, 258 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059D0D8), `this` back in eax (`mov eax,esi` at
// 0x0059D1B1).
// 0x0059D2A0, 220 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059D2B8), `this` back in eax at 0x0059D36B.
//
// One caller each and it is 0x005A6600 for both. After `push -1; push
// <handler>; push fs:0; push ecx; push ebx; push esi` the return address is at
// E and the arguments at E+4, E+8 and E+0xC. E+8 is the screen name and goes
// into +0x10 (`mov eax,[esp+0x20]` at 0x0059D0E8 over three pushes); E+4 is
// the owner the subobject at +0x30 registers itself with (`mov ecx,[esp+0x20]`
// at 0x0059D109, one push later). The third word is never read and is declared
// only so the stack carries the original's count.
//
// Both carry an SEH registration and raise the try level to 1 once the
// subobject is alive (`mov [esp+0x20],ebx` at 0x0059D116, `mov [esp+0x1C],0x1`
// at 0x0059D133). The module is built -fno-exceptions and neither is
// reproduced; the precedent is src/game/attrib/legacy/create.cpp.
//
// The vtable slots are written more than once each because MSVC expanded three
// constructors into one another: +0x00 takes 0x008A1E80 and then the final
// one, +0x30 takes 0x00890970, an intermediate (0x008A0400 and 0x008A040C),
// and then the final one. The key the subobject registers under -- 0x005657B0
// and 0x004060A0 -- is an address in .text, a six-byte relay, which is how the
// sorted map at 0x005D7930 is keyed.
//
// 0x0059D0C0 hashes 'CTS_GROUP' twice: once for the record it asks 0x0058BBD0
// for and drops, and once as the group of the 0x00524920 call whose entry is
// the hash of 'HIDE'. Both hashes are computed by the original at the point of
// use rather than kept, and the argument order at that call is read off the
// pushes: [esp] the screen, [esp+4] the group, [esp+8] the entry, [esp+0xC]
// the flag 1.
//
// 0x0059D2A0 keeps the record 0x0058BBD0 answers in +0x48 and hands the same
// value straight to 0x00514D10 with key 0x0016A259 and the clearing flag set.

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kHide = NFS_DATA_LOCATION(rdata_0089E384);  // "HIDE"

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x005D7930: thiscall, `ret 0x8`. Ours as nfs::stl::SortedInsert8.
using InsertFn = void* NFS_THISCALL(void* map, unsigned key, const void* value);

// 0x0058BBD0: thiscall, `ret 0x4`. Ours as nfs::sweep22::ExpandRecord_58bbd0.
using RecordFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x005AF1C0: cdecl, one stack word. Ours as nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

// 0x00524920: cdecl, four stack words. Ours as
// nfs::frontend::SelectChildByKey_524920.

// 0x005251E0: cdecl, two stack words. Ours as
// nfs::frontend::SelectNodeOfKind2_5251e0.
using NodeFn = void*(const char* screen, const void* key);

// 0x00514D10: cdecl, three stack words. Ours as
// nfs::frontend::SelectEntryByKey.

// The key of a node, handed to the lookup as the pointer it takes.
const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }

}  // namespace

void* NFS_THISCALL ConstructCtsGroupPanel_59d0c0(void* self, void* owner,
                                                 const char* screen,
                                                 void* unused) {
    auto* const obj = static_cast<CostToState*>(self);
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    obj->field_0 = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    obj->field_18 = 0x00001000u;
    obj->field_1c = 0u;
    obj->field_20 = 0u;
    obj->field_24 = 0u;
    obj->field_28 = 0u;

    obj->field_30 = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    obj->field_34 = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x005657b0u),
                                         Field(self, 0x30));
    obj->field_30 = NFS_AT(rdata_008A02A0, 0x160);

    obj->field_0 = NFS_AT(rdata_008A1F2C, 0x38);
    obj->field_30 = NFS_AT(rdata_008A1F2C, 0x2c);
    obj->field_38 = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    obj->field_40 = 0u;
    At<unsigned>(self, 0x44) = 0u;

    // The record is asked for and the answer dropped: no store after the call.
    ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A04A4, 0x4))));

    const unsigned entry = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kHide)));
    const unsigned group =
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A04A4, 0x4)));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(At<const char*>(self, 0x10), group, entry, 1u);

    obj->field_48 = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        At<const char*>(self, 0x10), Key(0x3ff5f33cu));
    obj->field_4c = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        At<const char*>(self, 0x10), Key(0x64247241u));

    return self;
}

void* NFS_THISCALL Construct_59d2a0(void* self, void* owner,
                                    const char* screen, void* unused) {
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x00001000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x004060a0u),
                                         Field(self, 0x30));
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x16c);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1F2C, 0x4c);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A1F2C, 0x40);
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned>(self, 0x3c) = 0u;

    void* const record =
        ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, 0xea903012u);
    At<void*>(self, 0x48) = record;
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(record), 0x0016a259u, 1);

    At<void*>(self, 0x40) = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        At<const char*>(self, 0x10), Key(0x9b0ac8cau));
    At<void*>(self, 0x44) = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        At<const char*>(self, 0x10), Key(0x41a55ecfu));

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059d0c0, nfs::frontend::ConstructCtsGroupPanel_59d0c0);
NFS_DIAGNOSTIC_CODE(0x0059d0c0, nfs::frontend::ConstructCtsGroupPanel_59d0c0);
NFS_BIND_CODE(0x0059d2a0, nfs::frontend::Construct_59d2a0);
NFS_DIAGNOSTIC_CODE(0x0059d2a0, nfs::frontend::Construct_59d2a0);
