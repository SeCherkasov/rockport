#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/messages/genericmessage.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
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



// Two more constructors the factory at 0x005A6600 builds, kept together
// because both splice into the circular list at +0x08 through the same three
// lines and differ in what they register and look up.
//
// 0x0059DEE0, 309 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059DEFD), `this` back in eax (`mov eax,esi` at
// 0x0059E003).
// 0x0059E420, 315 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059E43D), `this` back in eax at 0x0059E549.
//
// One caller each, 0x005A6600 both times. After `push -1; push <handler>; push
// fs:0; push ecx` the return address is at E and the arguments at E+4, E+8 and
// E+0xC. E+8 is the screen name that goes into +0x10 (`mov eax,[esp+0x18]` at
// 0x0059DEF6, one push standing) and E+4 the owner the subobject at +0x30
// registers itself with (`mov ecx,[esp+0x24]` at 0x0059DF2A, five pushes
// standing). The third word is never read and is declared only so the stack
// carries the original's count.
//
// Both open an SEH registration and raise the try level to 1 once the
// subobject is alive (`mov [esp+0x24],ebx` at 0x0059DF37 and `mov
// [esp+0x24],0x1` at 0x0059DF5A). The module is built -fno-exceptions and
// neither the registration nor the unwind is reproduced; the precedent is
// src/game/attrib/legacy/create.cpp.
//
// Both write each vtable slot more than once because MSVC expanded three
// constructors into one another. The key the subobject registers under --
// 0x005650B0 and 0x00565430 -- is an address in .text, a six-byte relay, which
// is how the sorted map at 0x005D7930 is keyed.
//
// 0x0059DEE0 clears the text field at +0x4C by copying the word at 0x00890978
// into it: that word is the third slot of the table at 0x00890970 and it is
// zero, so the copy is `strcpy(self+0x4C, "")`. The field it clears runs up to
// the two that follow it, +0x8C and +0x90.
//
// The second lookup of 0x0059DEE0 -- key 0xCAEC9D04 -- goes onto the list and
// nowhere else: there is no store after 0x0059DFDA, and +0x44 keeps the zero
// written at 0x0059DF6C. That is the original's own shape.
//
// 0x0059E420 ends by reading two steps into the node it found for key
// 0x1FDAF669: +0x2C then +0x38, and only when the node is there
// (`je 0x59E544` at 0x0059E539). +0x50 keeps the zero written at 0x0059E4AD
// otherwise.
//
// Both keep the splice on the path where the slot pool answered nothing --
// 0x0059DFBA and 0x0059E502 clear eax and fall into the same four stores. That
// null is proved by the branch directly above it, so the node goes through the
// barrier from opaque.h first; without it GCC may fold the stores together
// with the branch that produced the zero.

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

// 0x005AF1C0: cdecl, one stack word. Ours as nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

// 0x00460C70: cdecl, two stack words, bStrCpy. Ours as nfs::str::Copy.
using CopyFn = char*(char* destination, const char* source);

// The key of a node, handed to the lookup as the pointer it takes.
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

void* NFS_THISCALL Construct_59dee0(void* self, void* owner,
                                    const char* screen, void* unused) {
    auto* const genericmessage = static_cast<::nfs::frontend::GenericMessage*>(self);
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    genericmessage->field_0 = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    genericmessage->field_10 = screen;
    genericmessage->field_18 = 0x01000000u;
    genericmessage->field_1c = 0u;
    genericmessage->field_20 = 0u;
    genericmessage->field_24 = 0u;
    genericmessage->field_28 = 0u;

    genericmessage->field_30 = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    genericmessage->field_34 = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x005650b0u),
                                         Field(self, 0x30));
    genericmessage->field_30 = NFS_AT(rdata_008A02A0, 0x10);

    genericmessage->field_0 = NFS_AT(rdata_008A2070, 0x2c);
    genericmessage->field_30 = NFS_AT(rdata_008A2070, 0x18);
    genericmessage->field_44 = 0u;
    genericmessage->field_48 = 0u;
    genericmessage->field_8c = 0u;
    genericmessage->field_90 = 0u;
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        static_cast<char*>(Field(self, 0x4c)),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

    genericmessage->field_38 =
        ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, 0x32a7a521u);

    void* const first = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        genericmessage->field_10, Key(0x6dd754ecu));
    if (first != nullptr) {
        AppendValue(head, first);
    }
    genericmessage->field_40 = first;

    // The second one is only put on the list; nothing keeps it in a field.
    void* const second = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        genericmessage->field_10, Key(0xcaec9d04u));
    if (second != nullptr) {
        AppendValue(head, second);
    }

    return self;
}

void* NFS_THISCALL ConstructSpeedbreakerMeter_59e420(void* self, void* owner,
                                                     const char* screen,
                                                     void* unused) {
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x00040000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x00565430u),
                                         Field(self, 0x30));
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x70);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A210C, 0x8);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A210C);
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned char>(self, 0x3c) = 1u;
    ::nfs::StoreWord(self, 0x50, 0u);

    // The record is asked for and the answer dropped: no store after the call.
    ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A211C))));

    At<void*>(self, 0x40) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10),
        Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
            Text(NFS_AT(rdata_008A20EC)))));  // "SPEEDBREAKER_METER_ICON_GROUP"

    void* const image = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10),
        Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
            Text(NFS_AT(rdata_008A20CC)))));  // "Speedbreaker_Meter_Multi_Image"
    if (image != nullptr) {
        AppendValue(head, image);
    }
    At<void*>(self, 0x44) = image;

    At<void*>(self, 0x48) =
        ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, 0x82d60021u);

    void* const node = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x1fdaf669u));
    At<void*>(self, 0x4c) = node;
    if (node != nullptr) {
        At<void*>(self, 0x50) = At<void*>(At<void*>(node, 0x2c), 0x38);
    }

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059dee0, nfs::frontend::Construct_59dee0);
NFS_DIAGNOSTIC_CODE(0x0059dee0, nfs::frontend::Construct_59dee0);
NFS_BIND_CODE(0x0059e420, nfs::frontend::ConstructSpeedbreakerMeter_59e420);
NFS_DIAGNOSTIC_CODE(0x0059e420, nfs::frontend::ConstructSpeedbreakerMeter_59e420);
