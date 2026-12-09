#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/infractions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SelectByName(const char* name, const void* key);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl
namespace nfs::str {
int Format(char* destination, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22



// 0x005A1380, 363 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x005A139F), `this` back in eax (`mov eax,esi` at
// 0x005A14D9). One caller, 0x005A6600, the factory that builds the HUD parts
// by index.
//
// After `push -1; push <handler>; push fs:0; sub esp,0x24` the return address
// is at R and the arguments at R+4, R+8 and R+0xC. R+8 is the screen name and
// goes into +0x10 (`mov eax,[esp+0x38]` at 0x005A1398); R+4 is the owner the
// subobject at +0x30 registers itself with (`mov ecx,[esp+0x44]` at
// 0x005A13CC, four pushes later). The third word is never read and is declared
// only so the stack carries the original's count.
//
// The 0x24 bytes the frame reserves are the text buffer the loop formats into:
// `lea eax,[esp+0x18]` at 0x005A14A4 with one push standing is R-0x2C, and the
// reserved block runs from R-0x30 to R-0x0C, so the buffer is the 0x20 bytes
// above the slot at R-0x30 that the SEH record uses. The buffer is sized here
// from the frame and not from a round number.
//
// The SEH registration and the try level raised at 0x005A13F8 are not
// reproduced: the module is built -fno-exceptions, and the precedent is
// src/game/attrib/legacy/create.cpp.
//
// The vtable slots are written twice each because MSVC expanded three
// constructors into one another. The key the subobject registers under,
// 0x00565AA0, is an address in .text -- a six-byte relay -- which is how the
// sorted map at 0x005D7930 is keyed.
//
// +0x18 is cleared and +0x1C is set to 2; the record 0x0058BBD0 answers for
// the hash of 'INFRACTIONS_HEADER_GROUP' is dropped, there is no store after
// the call at 0x005A1415.
//
// Two nodes go on the circular list at +0x08: 'GENERIC_ICONS' through
// 0x00524850 into +0x38 as well, and 'TOTAL_INFRACTIONS_TEXT' through
// 0x005251E0 into +0x4C as well. Both keep the splice on the path where the
// slot pool answered nothing (`xor eax,eax` at 0x005A1445 and 0x005A1482);
// that null is proved by the branch above it, so the node goes through the
// barrier from opaque.h first.
//
// The loop is the original's own -- four turns, 'INFRACTION_GROUP_%d' with 1
// through 4, each hashed and asked of 0x0058BBD0, the answers landing in
// +0x3C, +0x40, +0x44 and +0x48 (ebx walks up by four from `lea ebx,[esi+0x3c]`
// at 0x005A1496, and `cmp eax,0x4; jl` at 0x005A14CF ends it).

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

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

// 0x00466410: cdecl, no arguments. Ours as nfs::memory::PooledListNodes::Allocate.

// 0x00524850: cdecl, two stack words. Ours as nfs::frontend::SelectByName.
using SelectFn = void*(const char* screen, const void* key);

// 0x005251E0: cdecl, two stack words. Ours as
// nfs::frontend::SelectNodeOfKind2_5251e0.
using NodeFn = void*(const char* screen, const void* key);

// 0x005AF1C0: cdecl, one stack word. Ours as nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

// 0x004647C0: cdecl and variadic. Ours as nfs::str::Format.
using FormatFn = int(char* destination, const char* format, ...);

const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }

// A node off the slot pool carrying `value`, spliced in just before the head.
void AppendValue(void* head, void* value) {
    void* node = ::nfs::memory::PooledListNodes::Allocate();
    if (node != nullptr) {
        At<void*>(node, 0x08) = value;
    }
    node = ::nfs::Opaque(node);

    void* const last = At<void*>(head, 0x04);
    At<void*>(last, 0x00) = node;
    At<void*>(head, 0x04) = node;
    At<void*>(node, 0x04) = last;
    At<void*>(node, 0x00) = head;
}

}  // namespace

void* NFS_THISCALL ConstructInfractionPanel_5a1380(void* self, void* owner,
                                                   const char* screen,
                                                   void* unused) {
    auto* const panel = static_cast<::nfs::frontend::Infractions*>(self);
    static_cast<void>(unused);

    char text[0x20];
    void* const head = Field(self, 0x08);

    panel->field_0 = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    panel->field_10 = screen;
    panel->field_18 = 0u;
    panel->field_1c = 2u;
    panel->field_20 = 0u;
    panel->field_24 = 0u;
    panel->field_28 = 0u;

    panel->field_30 = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    panel->field_34 = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x00565aa0u),
                                         Field(self, 0x30));
    panel->field_30 = NFS_AT(rdata_008A02A0, 0x1d8);

    panel->field_0 = NFS_AT(rdata_008A2684, 0x8);
    panel->field_30 = NFS_AT(rdata_008A2684);

    // The record is asked for and the answer dropped: no store after the call.
    ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self,
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A2694))));

    void* const icons = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        panel->field_10,
        Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A2674)))));
    if (icons != nullptr) {
        AppendValue(head, icons);
    }
    panel->field_38 = icons;

    void* const total = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        panel->field_10,
        Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A265C)))));
    if (total != nullptr) {
        AppendValue(head, total);
    }
    panel->field_4c = total;

    unsigned char* slot = static_cast<unsigned char*>(Field(self, 0x3c));
    for (int index = 1; index <= 4; ++index) {
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(text, Text(NFS_AT(rdata_008A2648)),
                                             index);
        At<void*>(slot, 0x0) = ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
            self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text));
        slot += 4;
    }

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a1380, nfs::frontend::ConstructInfractionPanel_5a1380);
NFS_DIAGNOSTIC_CODE(0x005a1380, nfs::frontend::ConstructInfractionPanel_5a1380);
