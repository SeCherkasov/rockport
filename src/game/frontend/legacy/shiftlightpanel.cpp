#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SelectByName(const char* name, const void* key);
void* SelectNodeOfKind1_5251a0(const char* screen, const void* key);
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



// Shift-light panel construction, 0x005A0C60: thiscall, three stack words,
// RET12 and full self EAX. Its existing implementation remains here.
// Native EH for this separate constructor is not reproduced by this legacy TU.
// The null slot-pool splice policy is retained by AppendValue below.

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

// 0x005251A0: cdecl, two stack words. Ours as
// nfs::frontend::SelectNodeOfKind1_5251a0.
using NodeFn = void*(const char* screen, const void* key);

// 0x00524850: cdecl, two stack words. Ours as nfs::frontend::SelectByName.
using SelectFn = void*(const char* screen, const void* key);

// 0x005AF1C0: cdecl, one stack word. Ours as nfs::str::HashUpperUnsigned.
using HashFn = unsigned(const char* text);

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

void* NFS_THISCALL ConstructShiftLightPanel_5a0c60(void* self, void* owner,
                                                   const char* screen,
                                                   void* unused) {
    static_cast<void>(unused);

    void* const head = Field(self, 0x08);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x00) = head;
    At<void*>(head, 0x04) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 0x20000000u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned char>(self, 0x28) = 0u;

    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(owner, CodeAddress(0x00565200u),
                                         Field(self, 0x30));
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0x44);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A25B8, 0x10);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A25B8);
    At<unsigned>(self, 0x4c) = 1u;
    At<unsigned>(self, 0x50) = 0u;
    At<unsigned>(self, 0x54) = 0u;
    At<unsigned>(self, 0x58) = 0u;
    At<unsigned char>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x60) = 0u;

    void* const light = ::nfs::Named<NodeFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        At<const char*>(self, 0x10),
        Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A2210)))));
    if (light != nullptr) {
        AppendValue(head, light);
    }
    At<void*>(self, 0x38) = light;

    At<void*>(self, 0x3c) = ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self,
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A2598))));
    At<void*>(self, 0x40) = ::nfs::Named<RecordFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A258C))));

    At<void*>(self, 0x44) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A257C)))));
    At<void*>(self, 0x48) = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_008A2568)))));

    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a0c60, nfs::frontend::ConstructShiftLightPanel_5a0c60);
NFS_DIAGNOSTIC_CODE(0x005a0c60, nfs::frontend::ConstructShiftLightPanel_5a0c60);
