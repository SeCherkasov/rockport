#include "game/array/element_lifetime.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/legacy/class_008a2c30.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/storage/fixed_cell_pools.h"
#include "game/frontend/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL SetText_5b5bb0(void* self, const char* name);
void NFS_THISCALL SetCount_5bb370(void* self, unsigned count);
void* NFS_STDCALL FindByName_5b5b10(const char* name, void* head);
}  // namespace nfs::frontend
namespace nfs::stl {
}  // namespace nfs::stl



// AddPair, Assign, Construct and others, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B73F0, 33 bytes. Destructor body: [this] takes vtable 0x008A2C2C,
// the buffer at +0xC (when present) goes to 0x00652B10 (cdecl), then
// [this] takes the base vtable 0x008A2C14. Thiscall, no words, bare `ret`.

void NFS_THISCALL Destroy_5b73f0(void* self) {
    At<unsigned>(self, 0x0u) = NFS_AT(rdata_008A2C14, 0x18);
    if (At<void*>(self, 0xcu) != nullptr) {
        ::nfs::memory::runtime::Release(At<void*>(self, 0xcu));
    }
    At<unsigned>(self, 0x0u) = NFS_AT(rdata_008A2C14);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BA240, 96 bytes. Constructor: +0x04 and +0x08 take 0xABADCAFE,
// +0x0C, +0x14 and +0x10 zero, the vtable 0x008A2C30, and the name at +0x0C
// of the argument goes to 0x005B5BB0 (thiscall, `ret 0x4`). The EH frame
// only unwinds. thiscall, `ret 0x4`, answers this.
using SetText5ba240Fn = bool NFS_THISCALL(void* self, const char* name);

void* NFS_THISCALL Construct_5ba240(void* self, void* source) {
    auto* const obj = static_cast<Class_008A2C30*>(self);
    obj->field_4 = 0xabadcafeu;
    obj->field_8 = 0xabadcafeu;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x14) = 0;
    obj->field_10 = 0;
    obj->field_0 = NFS_AT(rdata_008A2C14, 0x1c);
    ::nfs::Named<SetText5ba240Fn>(&::nfs::frontend::SetText_5b5bb0)(self,
                                                At<const char*>(source, 0xc));
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

using Elements5ba370Fn = void NFS_STDCALL(void* array, unsigned width,
                                          int count, unsigned destructor);

}  // namespace

// 0x005BA370, 90 bytes. Deleting destructor. Flag bit 1 marks an array:
// the count sits in the word before it, the 0x10-byte elements go through
// 0x007C8F50 (stdcall, four words) with the element destructor 0x005B9540,
// and bit 0 frees the whole block from its count word through 0x00652B10;
// the answer is that block. Otherwise vtable 0x008A2C18, 0x005B3B20
// (thiscall), and bit 0 frees the object through 0x00652B00; the answer
// is the object. thiscall, `ret 0x4`.
void* NFS_THISCALL Delete_5ba370(void* self, unsigned char flags) {
    auto* const obj = static_cast<FEOwningList*>(self);
    if ((flags & 2u) != 0) {
        unsigned char* const block = static_cast<unsigned char*>(self) - 4;
        ::nfs::array::DestroyElements(
            self, 0x10u, At<int>(block, 0x0), &FEOwningList::DestroyElement);
        if ((flags & 1u) != 0) {
            ::nfs::memory::runtime::Release(block);
        }
        return block;
    }
    obj->field_0 = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(self));
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BB4E0, 54 bytes. Appends a response: the count (+0x10) grows by one
// through FEMessageResponse::SetCount (0x005BB370, thiscall, `ret 0x4`),
// the new 12-byte record of +0x14 gets the first argument as its first
// word and the second through FEResponse::SetParam (0x005B6DF0, thiscall,
// `ret 0x4`). Answers the record's index. thiscall, `ret 0x8`.
using Word5bb4e0Fn = void NFS_THISCALL(void* self, unsigned word);

// 0x005BB4A0, 50 bytes. The plain twin of 0x005BB4E0: after SetCount
// (0x005BB370) the new 12-byte record of +0x14 takes both arguments as
// its first two words (+0x14 re-read for each). Answers the index.
// thiscall, `ret 0x8`.
unsigned NFS_THISCALL AddPair_5bb4a0(void* self, unsigned first,
                                     unsigned second) {
    const unsigned index = At<unsigned>(self, 0x10);
    ::nfs::Named<Word5bb4e0Fn>(&::nfs::frontend::SetCount_5bb370)(self, index + 1);
    At<unsigned>(At<void*>(self, 0x14), index * 12) = first;
    At<unsigned>(At<void*>(self, 0x14), index * 12 + 4) = second;
    return index;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BB5C0, 23 bytes. Constructor: words +0x04..+0x0C and byte +0x10
// cleared, vtable 0x008A2D48. Thiscall, no stack words, `ret`, answers
// this.
void* NFS_THISCALL Construct_5bb5c0(void* self) {
    At<unsigned>(self, 0x8u) = 0u;
    At<unsigned>(self, 0xcu) = 0u;
    At<unsigned>(self, 0x4u) = 0u;
    At<unsigned>(self, 0x0u) = NFS_AT(rdata_008A2D18, 0x30);
    At<unsigned char>(self, 0x10u) = 0;
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BB850, 90 bytes. Finds an object by hash: with a package name, the
// package named so in the list at +0xE0 (0x005B5B10, stdcall, `ret 0x8`)
// is asked alone and its answer returned; without one, every package of
// that list (next at +0x4) is asked in turn through 0x005B8550 (thiscall,
// `ret 0x4`) and the first non-null answer returned. thiscall, `ret 0x8`.
using Package5bb850Fn = void* NFS_STDCALL(const char* name, void* head);

void* NFS_THISCALL FindObject_5bb850(void* self, unsigned hash,
                                     const char* package) {
    if (package != nullptr) {
        void* const found = ::nfs::Named<Package5bb850Fn>(&::nfs::frontend::FindByName_5b5b10)(
            package, At<void*>(self, 0xe0));
        if (found == nullptr) {
            return nullptr;
        }
        return static_cast<FEPackage*>(found)->FindObjectByHash(hash);
    }
    for (void* node = At<void*>(self, 0xe0); node != nullptr;
         node = At<void*>(node, 0x4)) {
        void* const object =
            static_cast<FEPackage*>(node)->FindObjectByHash(hash);
        if (object != nullptr) {
            return object;
        }
    }
    return nullptr;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005BDA10, 40 bytes. Slot 4 of 0x8A2C14, the deleting destructor: the
// base table is restored (0x5AD560); with bit 0 of the flags the object's
// own slot 0 is called with 0 (0x5AD360 there, `ret 0x4`) and the object
// handed back to the pool object at 0x91DD2C (0x5B9410, thiscall, one
// word). Answers the object. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Delete_5bda10(void* self, unsigned flags) {
    using DestroyFn = void* NFS_THISCALL(void* self, unsigned flags);
    FEOwningListNode::RestoreFixedCellDispatchStorage(self);
    if ((flags & 1u) != 0) {
        Slot<DestroyFn>(self, 0x0)(self, 0);
        FEFixedCellPool::ReleaseKeys(
            reinterpret_cast<FEFixedCellPool*>(NFS_AT(bss_0091DD2C)), self);
    }
    return self;
}

}  // namespace nfs::frontend



NFS_BIND_CODE(0x005B73F0, nfs::frontend::Destroy_5b73f0);
NFS_DIAGNOSTIC_CODE(0x005B73F0, nfs::frontend::Destroy_5b73f0);
NFS_BIND_CODE(0x005b73d0,
            nfs::memory::DeleteOwnedStorage<0x005b73d0,
                &nfs::frontend::Destroy_5b73f0>);
NFS_DIAGNOSTIC_CODE(0x005b73d0,
            nfs::memory::DeleteOwnedStorage<0x005b73d0,
                &nfs::frontend::Destroy_5b73f0>);
NFS_BIND_CODE(0x005ba240, nfs::frontend::Construct_5ba240);
NFS_DIAGNOSTIC_CODE(0x005ba240, nfs::frontend::Construct_5ba240);
NFS_BIND_CODE(0x005ba370, nfs::frontend::Delete_5ba370);
NFS_DIAGNOSTIC_CODE(0x005ba370, nfs::frontend::Delete_5ba370);
NFS_BIND_CODE(0x005bb4a0, nfs::frontend::AddPair_5bb4a0);
NFS_DIAGNOSTIC_CODE(0x005bb4a0, nfs::frontend::AddPair_5bb4a0);
NFS_BIND_CODE(0x005bb5c0, nfs::frontend::Construct_5bb5c0);
NFS_DIAGNOSTIC_CODE(0x005bb5c0, nfs::frontend::Construct_5bb5c0);
NFS_BIND_CODE(0x005bb850, nfs::frontend::FindObject_5bb850);
NFS_DIAGNOSTIC_CODE(0x005bb850, nfs::frontend::FindObject_5bb850);
NFS_BIND_CODE(0x005bda10, nfs::frontend::Delete_5bda10);
NFS_DIAGNOSTIC_CODE(0x005bda10, nfs::frontend::Delete_5bda10);
