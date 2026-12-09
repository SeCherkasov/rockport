#include "game/memory/pools/pooled_list_nodes.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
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



// Two constructors of the same family, written together because they share the
// list append below and differ only in what they register and look up.
//
// 0x0059CC30, 374 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059CC4D) and `this` back in eax (`mov eax,esi` at
// 0x0059CD94).
// 0x0059CEC0, 318 bytes, thiscall -- `ret 0xC`, three stack words, `this` in
// ecx (`mov esi,ecx` at 0x0059CEDD), `this` back in eax at 0x0059CFEC.
//
// One caller each, and it is the same one: 0x005A6600, the factory that builds
// the HUD parts by index. The frame is the same in both: after `push -1; push
// <handler>; push fs:0; push ecx` the return address sits at E and the three
// arguments at E+4, E+8, E+0xC. Only the first two are read -- E+4 as the
// owner the subobject registers itself with (`mov ecx,[esp+0x24]` at
// 0x0059CC7A over five pushes) and E+8 as the screen name that goes into
// +0x10 (`mov eax,[esp+0x18]` at 0x0059CC46 over one). The third is never
// touched; it is declared so the word count on the stack is the original's.
//
// Both open with an SEH registration and move the try level to 1 once the
// subobject at +0x30 is alive (`mov [esp+0x24],ebx` at 0x0059CC87 and `mov
// [esp+0x20],0x1` at 0x0059CCCB, the same pair at 0x0059CF17 and 0x0059CF3A).
// The module is built -fno-exceptions; neither the registration nor the
// unwind is reproduced -- the precedent is src/game/attrib/legacy/create.cpp.
//
// The head of each body is three constructors MSVC expanded into one another,
// which is why the two vtable slots are written more than once: +0x00 takes
// 0x008A1E80 and then the final one, +0x30 takes 0x00890970, then an
// intermediate (0x008A0468 here, 0x008A0420 in the second), then the final
// one. The subobject at +0x30 registers itself in the owner's sorted map
// through 0x005D7930 under a key that is an address in .text -- 0x00565A30
// and 0x005658F0, six-byte relays -- which is how that map is keyed.
//
// The list at +0x08 is a circular list whose head is the field itself
// (`[edi]=edi; [edi+4]=edi`), and a node is {next, previous, value}. Both
// bodies append to it twice, and both keep the splice on the path where the
// slot pool answered nothing: 0x0059CD48 clears eax and falls into the same
// four stores. That null is proved by the branch right above it, so the node
// goes through the barrier from opaque.h before the splice; without it GCC is
// entitled to fold the writes together with the branch that produced the zero.
//
// The second body calls 0x0058BBD0 and drops the answer -- there is no store
// after `call` at 0x0059CF54 -- where the first keeps it in +0x38. That is the
// original's own shape.
//
// Field +0x60 of the first is 0x3E99999A, which is 0.3f; it is written through
// StoreWord so that a later reader of the same four bytes as a float is not
// allowed to miss the store.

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

// 0x00466410: cdecl, no arguments -- it tail-jumps into the pool allocator
// with the pool in ecx. Ours as nfs::memory::PooledListNodes::Allocate.

// 0x00524850: cdecl, two stack words. Ours as nfs::frontend::SelectByName.
using SelectFn = void*(const char* screen, const void* key);

// 0x005AF1C0: cdecl, one stack word. Ours as nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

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

void* NFS_THISCALL ConstructRadarPanel_59cc30(void* self, void* owner,
                                              const char* screen,
                                              void* unused) {
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x00200000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x00565a30u),
                                         Field(self, 0x30));
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x1c8);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1F2C, 0x10);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A1F2C);
    At<unsigned>(self, 0x54) = 0u;
    At<unsigned>(self, 0x58) = 0u;
    At<unsigned>(self, 0x5c) = 0u;
    ::nfs::StoreWord(self, 0x60, 0x3e99999au);  // 0.3f
    At<unsigned char>(self, 0x64) = 0u;
    At<unsigned char>(self, 0x65) = 0u;
    At<unsigned>(self, 0x68) = 0u;

    At<void*>(self, 0x38) =
        ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, 0x062743f5u);

    At<void*>(self, 0x3c) =
        ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(screen, Key(0x69aa01e7u));
    At<void*>(self, 0x40) =
        ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(screen, Key(0x9f59065au));
    At<void*>(self, 0x44) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A1F14)))));
    At<void*>(self, 0x48) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A1F08)))));

    void* const first = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x839e7d77u));
    if (first != nullptr) {
        AppendValue(head, first);
    }
    At<void*>(self, 0x4c) = first;

    void* const second = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x9ee06631u));
    if (second != nullptr) {
        AppendValue(head, second);
    }
    At<void*>(self, 0x50) = second;

    return self;
}

void* NFS_THISCALL Construct_59cec0(void* self, void* owner,
                                    const char* screen, void* unused) {
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x40004000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x005658f0u),
                                         Field(self, 0x30));
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x180);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1F2C, 0x24);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A1F2C, 0x18);
    At<unsigned char>(self, 0x38) = 1u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;

    // The answer of this one is dropped: there is no store after the call.
    ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(self, 0xc46a80a9u);

    At<void*>(self, 0x44) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x7f91da62u));
    At<void*>(self, 0x48) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x6f85ed55u));

    void* const first = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x862824c9u));
    if (first != nullptr) {
        AppendValue(head, first);
    }
    At<void*>(self, 0x50) = first;

    void* const second = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        At<const char*>(self, 0x10), Key(0x4b2cbe1bu));
    if (second != nullptr) {
        AppendValue(head, second);
    }
    At<void*>(self, 0x54) = second;

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059cc30, nfs::frontend::ConstructRadarPanel_59cc30);
NFS_DIAGNOSTIC_CODE(0x0059cc30, nfs::frontend::ConstructRadarPanel_59cc30);
NFS_BIND_CODE(0x0059cec0, nfs::frontend::Construct_59cec0);
NFS_DIAGNOSTIC_CODE(0x0059cec0, nfs::frontend::Construct_59cec0);
